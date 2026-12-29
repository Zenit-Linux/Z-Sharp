#define _GNU_SOURCE
#define ZS_RT_IMPL   /* zs_native.h: bez makr zv_int/zv_float/zv_null/zv_bool (tu są funkcjami) */
#include "zs_native.h"
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <errno.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <ctype.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <poll.h>
#include <fcntl.h>

ZsHandler *zs_h = NULL;
V zs_cur_exc;
int64_t zs_line = 0;
static int g_argc; static char **g_argv;

/* ───────── ZAMM (M4): Z# Adaptive Memory Management — areny łańcuchowe, BEZ odśmiecacza ─────────
 * Model (docs/MEMORY.md): każde wywołanie funkcji dostaje własną *arenę ramki* (łańcuch chunków 4…64 KiB, alokacja = przesunięcie wskaźnika).
 * Wyjście z ramki (`zs_leave`) zwalnia całą arenę jednym ruchem — bez skanowania sterty, bez pauz, bez zliczania referencji.
 *   • Poziom (level) wartości = głębokość ramki, która ją zaalokowała (tabela stron `zm_pgl`; duże obiekty: nagłówek). Poziom 0 = trwała (persistent).
 *   • Inwariant: wartość nigdy nie wskazuje na wartość o *wyższym* poziomie (młodszą). Gdy wartość miałaby uciec do starszej areny —
 *     `return` (do areny wywołującego), zapis do starszego kontenera (bariera `zm_bar`), pole statyczne, wyjątek (do ramki z `catch`) —
 *     jest *promowana*: kopiowana głęboko do areny docelowej (`zm_prom`, kolejka zamiast rekurencji). Obiekty mają tożsamość → po promocji
 *     stary egzemplarz dostaje wskaźnik przekierowujący `fwd` (wszystkie dostępy idą przez `obj_canon`).
 *   • Duże obiekty (> 16 KiB) to Large Object Space (malloc + lista przy arenie, zwalniane z areną); duże napisy są promowane bez kopiowania.
 * Strojenie/diagnostyka: ZS_MEM_STATS=1 (raport na stderr przy wyjściu). Runtime jest jednowątkowy. */
#include <sys/mman.h>
#define ZM_PAGE 4096u
#define ZM_MAXRUN 16u
#define ZM_LARGE ((size_t)(16 * 1024))
typedef struct ZmChunk { struct ZmChunk *next; uint32_t pages, pad; } ZmChunk;
typedef struct ZmLarge { struct ZmLarge *prev, *next; uint32_t level, pad; size_t size; } ZmLarge;
typedef struct { char *cur, *end; ZmChunk *chunks; ZmLarge *large; uint32_t next_pages; size_t used; } ZmArena;
static char *zm_base, *zm_lim; static uint32_t *zm_pgl; static size_t zm_npages, zm_top;
static ZmChunk *zm_freel[ZM_MAXRUN + 1]; static size_t zm_free_pages;
static ZmArena *zm_ar; static uint32_t zm_cap;
static ZmArena zm_a0;   /* arena poziomu 0 (trwała) — wspólna dla wszystkich zadań (każde zadanie ma własny stos aren 1..n) */
#define ZM_AR(l) ((l) == 0 ? &zm_a0 : &zm_ar[(l)])
uint32_t zs_depth; static uint32_t zm_tgt;
static int zm_inited, zm_stats_on;
static uint64_t zm_n_alloc, zm_b_alloc, zm_b_prom, zm_n_prom, zm_b_rel, zm_n_frames, zm_live, zm_peak, zm_n_unwind;

struct NetHfwd;
static void zm_oom(void) { fputs("zs: brak pamięci\n", stderr); exit(1); }
static void zm_init(void) {
    if (zm_inited) return; zm_inited = 1;
    static const size_t sz[] = {(size_t)64 << 30, (size_t)16 << 30, (size_t)4 << 30, (size_t)1 << 30, (size_t)256 << 20};
    for (size_t i = 0; i < sizeof sz / sizeof *sz && !zm_base; i++) {
        void *p = mmap(NULL, sz[i], PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        if (p != MAP_FAILED) { zm_base = p; zm_lim = zm_base + sz[i]; zm_npages = sz[i] / ZM_PAGE; }
    }
    if (!zm_base) zm_oom();
    void *t = mmap(NULL, zm_npages * sizeof(uint32_t), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (t == MAP_FAILED) zm_oom();
    zm_pgl = t; zm_cap = 256; zm_ar = calloc(zm_cap, sizeof *zm_ar); if (!zm_ar) zm_oom();
    const char *e = getenv("ZS_MEM_STATS"); if (e && e[0] == '1') zm_stats_on = 1;
}
static inline int zm_in(const void *p) { return (const char *)p >= zm_base && (const char *)p < zm_lim; }
static inline uint32_t zm_level(const void *p) { return zm_in(p) ? zm_pgl[(size_t)((const char *)p - zm_base) / ZM_PAGE] : ((const ZmLarge *)p)[-1].level; }
static ZmChunk *zm_take(uint32_t n, uint32_t level) {
    ZmChunk *c = NULL;
    if (zm_freel[n]) { c = zm_freel[n]; zm_freel[n] = c->next; zm_free_pages -= n; }
    else for (uint32_t m = n + 1; m <= ZM_MAXRUN; m++) if (zm_freel[m]) {
        c = zm_freel[m]; zm_freel[m] = c->next; ZmChunk *rest = (ZmChunk *)((char *)c + (size_t)n * ZM_PAGE);
        rest->pages = m - n; rest->next = zm_freel[m - n]; zm_freel[m - n] = rest; zm_free_pages -= n; break;
    }
    if (!c) { if (zm_top + n > zm_npages) zm_oom(); c = (ZmChunk *)(zm_base + zm_top * ZM_PAGE); zm_top += n; }
    c->pages = n; c->next = NULL;
    size_t pg = (size_t)((char *)c - zm_base) / ZM_PAGE; for (uint32_t i = 0; i < n; i++) zm_pgl[pg + i] = level;
    return c;
}
static void zm_put(ZmChunk *c) {
    uint32_t n = c->pages; zm_free_pages += n;
    if (zm_free_pages > 32768) madvise(c, (size_t)n * ZM_PAGE, MADV_DONTNEED);   /* zapas wolnych stron > 128 MiB wraca do systemu */
    c->pages = n; c->next = zm_freel[n]; zm_freel[n] = c;
}
static void *zm_slow(ZmArena *A, uint32_t level, size_t n) {
    if (n > ZM_LARGE) {
        ZmLarge *L = malloc(sizeof *L + n); if (!L) zm_oom();
        L->level = level; L->size = n; L->prev = NULL; L->next = A->large; if (A->large) A->large->prev = L; A->large = L;
        return L + 1;
    }
    uint32_t pages = A->next_pages ? A->next_pages : 1;
    while ((size_t)pages * ZM_PAGE - sizeof(ZmChunk) < n) pages <<= 1;
    ZmChunk *c = zm_take(pages, level); c->next = A->chunks; A->chunks = c;
    A->next_pages = pages < ZM_MAXRUN ? pages << 1 : ZM_MAXRUN;
    A->cur = (char *)c + sizeof *c; A->end = (char *)c + (size_t)pages * ZM_PAGE;
    void *p = A->cur; A->cur += n; return p;
}
static inline void *zm_alloc_at(uint32_t level, size_t n, int zero) {
    if (!zm_inited) zm_init();
    n = (n + 15) & ~(size_t)15; if (!n) n = 16;
    ZmArena *A = ZM_AR(level); void *p;
    zm_n_alloc++; zm_b_alloc += n; A->used += n; zm_live += n; if (zm_live > zm_peak) zm_peak = zm_live;
    if (n <= ZM_LARGE && (uintptr_t)A->cur + n <= (uintptr_t)A->end) { p = A->cur; A->cur += n; } else p = zm_slow(A, level, n);
    if (zero) memset(p, 0, n);
    return p;
}
static inline void *zm_alloc(size_t n, int atomic) { return zm_alloc_at(zm_tgt, n, !atomic); }
static void zm_free(void *p) {                      /* jawne zwolnienie dużego bufora (małe żyją do końca areny) */
    if (!p || zm_in(p)) return;
    ZmLarge *L = (ZmLarge *)p - 1; ZmArena *A = ZM_AR(L->level);
    if (L->prev) L->prev->next = L->next; else A->large = L->next;
    if (L->next) L->next->prev = L->prev;
    A->used -= L->size; zm_live -= L->size; free(L);
}
static void *zm_grow(uint32_t level, void *old, size_t oldn, size_t newn) {
    void *p = zm_alloc_at(level, newn, 0); if (old) { memcpy(p, old, oldn < newn ? oldn : newn); zm_free(old); } return p;
}
static void zm_release(ZmArena *A) {
    for (ZmChunk *c = A->chunks, *n; c; c = n) { n = c->next; zm_put(c); }
    for (ZmLarge *L = A->large, *n; L; L = n) { n = L->next; free(L); }
    zm_live -= A->used; zm_b_rel += A->used;
    A->chunks = NULL; A->large = NULL; A->cur = A->end = NULL; A->next_pages = 0; A->used = 0;
}
/* ── promocja (głęboka kopia do areny `L`) ── */
typedef struct ZObj { ZStr *cls; ZArr *f; struct ZObj *fwd; } ZObj;
typedef struct ZFn { V id; V cap; } ZFn;
static inline ZObj *obj_canon(void *p) { ZObj *x = p; while (x->fwd) x = x->fwd; return x; }
/* struct ZArr: zs_native.h (akcesory foreach i zi_index są inline w kodzie wygenerowanym) */
static V **zm_wl; static size_t zm_wn, zm_wcap;
static void zm_wpush(V *s) {
    if (s->tag < ZS_STR) return;
    if (zm_wn == zm_wcap) { zm_wcap = zm_wcap ? zm_wcap * 2 : 1024; zm_wl = realloc(zm_wl, zm_wcap * sizeof *zm_wl); if (!zm_wl) zm_oom(); }
    zm_wl[zm_wn++] = s;
}
static ZStr *zm_str_to(ZStr *s, uint32_t L) {
    uint32_t lv = zm_level(s); if (lv <= L) return s;
    if (!zm_in(s)) {                                  /* duży napis: zmiana właściciela zamiast kopiowania */
        ZmLarge *h = (ZmLarge *)s - 1; ZmArena *A = ZM_AR(lv), *B = ZM_AR(L);
        if (h->prev) h->prev->next = h->next; else A->large = h->next;
        if (h->next) h->next->prev = h->prev;
        A->used -= h->size; zm_live -= h->size; B->used += h->size; zm_live += h->size;
        h->level = L; h->prev = NULL; h->next = B->large; if (B->large) B->large->prev = h; B->large = h; return s;
    }
    size_t n = sizeof(ZStr) + (size_t)s->len + 1; ZStr *d = zm_alloc_at(L, n, 0); memcpy(d, s, n); zm_b_prom += n; zm_n_prom++; return d;
}
static ZArr *zm_arr_to(ZArr *o, uint32_t L) {
    ZArr *a = zm_alloc_at(L, sizeof *a, 1); a->rc = 1; a->n = o->n; a->next = o->next; a->cap = o->n < 4 ? 4 : o->n;
    a->keys = zm_alloc_at(L, sizeof(V) * (size_t)a->cap, 0); a->vals = zm_alloc_at(L, sizeof(V) * (size_t)a->cap, 0);
    memcpy(a->keys, o->keys, sizeof(V) * (size_t)o->n); memcpy(a->vals, o->vals, sizeof(V) * (size_t)o->n);
    zm_b_prom += sizeof *a + 2 * sizeof(V) * (size_t)o->n; zm_n_prom++;
    for (int64_t i = 0; i < a->n; i++) { zm_wpush(&a->keys[i]); zm_wpush(&a->vals[i]); }
    return a;
}
static void zm_prom_one(V *s, uint32_t L) {
    switch (s->tag) {
        case ZS_STR: s->u.s = zm_str_to(s->u.s, L); break;
        case ZS_ARRAY: if (zm_level(s->u.a) > L) s->u.a = zm_arr_to(s->u.a, L); break;
        case ZS_OBJ: {
            ZObj *x = obj_canon(s->u.p);
            if (zm_level(x) > L) {
                ZObj *n = zm_alloc_at(L, sizeof *n, 1); x->fwd = n; n->fwd = NULL;
                n->cls = zm_str_to(x->cls, L); n->f = zm_arr_to(x->f, L); zm_n_prom++; x = n;
            }
            s->u.p = x; break;
        }
        case ZS_EXC: if (zm_level(s->u.x) > L) { ZExc *n = zm_alloc_at(L, sizeof *n, 1); *n = *s->u.x; s->u.x = n; zm_wpush(&n->msg); zm_n_prom++; } break;
        case ZS_FN: if (zm_level(s->u.p) > L) { ZFn *n = zm_alloc_at(L, sizeof *n, 1); *n = *(ZFn *)s->u.p; s->u.p = n; zm_wpush(&n->id); zm_wpush(&n->cap); zm_n_prom++; } break;
        default: break;
    }
}
static V zm_prom(V v, uint32_t L) {
    size_t base = zm_wn; V r = v; zm_prom_one(&r, L);
    while (zm_wn > base) { V *s = zm_wl[--zm_wn]; zm_prom_one(s, L); }
    return r;
}
/* bariera zapisu: wartość zapisywana do kontenera `owner` nie może być młodsza od niego */
static inline V zm_bar(V v, const void *owner) {
    if (v.tag < ZS_STR) return v;
    if (v.tag == ZS_OBJ) v.u.p = obj_canon(v.u.p);
    uint32_t lo = zm_level(owner);
    if (zm_level(v.u.p) > lo) v = zm_prom(v, lo);
    return v;
}
/* ── ramki ── */
static void zm_unwind(uint32_t to) { while (zs_depth > to) { zm_release(&zm_ar[zs_depth]); zs_depth--; zm_n_unwind++; } zm_tgt = zs_depth; }
/* regiony iteracji pętli: promocja zmiennej przenoszonej między iteracjami do poziomu `lvl` + zwolnienie aren głębszych niż `lvl` */
V zs_carry_slow(V v, uint32_t lvl) {
    if (v.tag == ZS_OBJ) v.u.p = obj_canon(v.u.p);
    return zm_level(v.u.p) > lvl ? zm_prom(v, lvl) : v;
}
V zs_carry_v(V v, uint32_t lvl) { return zs_carry(v, lvl); }   /* wersja dla LLVM (wszystkie tagi) */
void zs_pop(uint32_t lvl) { if (zs_depth > lvl) zm_unwind(lvl); }
uint32_t zs_cur_depth(void) { return zs_depth; }
uint32_t zs_enter(void) {
    if (!zm_inited) zm_init();
    if (zs_depth + 2 >= zm_cap) { uint32_t nc = zm_cap * 2; zm_ar = realloc(zm_ar, nc * sizeof *zm_ar); if (!zm_ar) zm_oom(); memset(zm_ar + zm_cap, 0, (nc - zm_cap) * sizeof *zm_ar); zm_cap = nc; }
    zs_depth++; zm_tgt = zs_depth; zm_n_frames++; return zs_depth;
}
V zs_leave(uint32_t fl, V r) {                      /* wyjście z ramki `fl`: zwalnia także otwarte regiony pętli (return w pętli) */
    if (r.tag >= ZS_STR) {
        if (r.tag == ZS_OBJ) r.u.p = obj_canon(r.u.p);
        if (zm_level(r.u.p) >= fl) r = zm_prom(r, fl - 1);
    }
    zm_unwind(fl - 1); return r;
}
void zs_try_push(ZsHandler *h) { h->prev = zs_h; h->depth = zs_depth; zs_h = h; }
static void zm_report(void) {
    if (!zm_stats_on) return;
    fprintf(stderr, "[zs-zamm] alokacje=%llu (%llu B) ramki=%llu zwolnione=%llu B promocje=%llu (%llu B) odwinięte=%llu żywe=%llu B szczyt=%llu B strony=%zu\n",
            (unsigned long long)zm_n_alloc, (unsigned long long)zm_b_alloc, (unsigned long long)zm_n_frames, (unsigned long long)zm_b_rel,
            (unsigned long long)zm_n_prom, (unsigned long long)zm_b_prom, (unsigned long long)zm_n_unwind, (unsigned long long)zm_live, (unsigned long long)zm_peak, zm_top);
}
#define gc_alloc(n, a) zm_alloc((n), (a))
#define gc_alloc_scan(n) zm_alloc((n), 0)
#define gc_free(p) zm_free(p)

/* ───────── pamięć ───────── */
static void *xmalloc(size_t n) { void *p = malloc(n ? n : 1); if (!p) { fputs("zs: brak pamięci\n", stderr); exit(1); } return p; }
static void *xrealloc(void *q, size_t n) { void *p = realloc(q, n ? n : 1); if (!p) { fputs("zs: brak pamięci\n", stderr); exit(1); } return p; }

/* ───────── wartości podstawowe ───────── */
V zv_null(void) { V v; v.tag = ZS_NULL; v.u.i = 0; return v; }
V zv_bool(int b) { V v; v.tag = ZS_BOOL; v.u.i = b ? 1 : 0; return v; }
V zv_int(int64_t i) { V v; v.tag = ZS_INT; v.u.i = i; return v; }
V zv_float(double f) { V v; v.tag = ZS_FLOAT; v.u.f = f; return v; }
static ZStr *mkstr(int64_t n) { ZStr *s = gc_alloc(sizeof(ZStr) + (size_t)n + 1, 1); s->len = n; s->d[n] = 0; return s; }
V zv_strn(const char *p, int64_t n) { ZStr *s = mkstr(n); if (n) memcpy(s->d, p, (size_t)n); V v; v.tag = ZS_STR; v.u.s = s; return v; }
V zv_str(const char *p) { return zv_strn(p, (int64_t)strlen(p)); }
int64_t zv_i(V v) { return v.u.i; }

/* extern "lib" { ... } — konwersje V <-> C (backend LLVM; backend C generuje własne wersje inline) */
const char *zs_x_s(V v, const char *fn, int n) {
    if (v.tag == ZS_NULL) return 0;
    if (v.tag == ZS_STR) return v.u.s->d;
    zs_die("extern `%s`: argument %d ma być napisem, jest %s", fn, n, zv_tn(v));
}
int64_t zs_x_i(V v, const char *fn, int n) {
    if (v.tag == ZS_INT || v.tag == ZS_BOOL) return v.u.i;
    if (v.tag == ZS_NULL) return 0;
    if (v.tag == ZS_FLOAT) return (int64_t)v.u.f;
    zs_die("extern `%s`: argument %d ma być liczbą, jest %s", fn, n, zv_tn(v));
}
double zs_x_f(V v, const char *fn, int n) {
    if (v.tag == ZS_FLOAT) return v.u.f;
    if (v.tag == ZS_INT || v.tag == ZS_BOOL) return (double)v.u.i;
    if (v.tag == ZS_NULL) return 0.0;
    zs_die("extern `%s`: argument %d ma być liczbą, jest %s", fn, n, zv_tn(v));
}
V zs_x_rs(const char *p) { return p ? zv_str(p) : zv_null(); }

const char *zv_tn(V v) {
    if (v.tag == ZS_FN) return "function";
    if (v.tag == ZS_OBJ) return obj_canon(v.u.p)->cls->d;
    switch (v.tag) {
        case ZS_NULL: return "null"; case ZS_BOOL: return "bool"; case ZS_INT: return "int"; case ZS_FLOAT: return "float";
        case ZS_STR: return "string"; case ZS_ARRAY: return "array"; default: return "object";
    }
}

/* ───────── bufor tekstowy ───────── */
typedef struct { char *d; size_t n, cap; } Buf;
static void bput(Buf *b, const char *p, size_t n) {
    if (b->n + n + 1 > b->cap) { b->cap = (b->n + n + 1) * 2 + 32; b->d = xrealloc(b->d, b->cap); }
    memcpy(b->d + b->n, p, n); b->n += n; b->d[b->n] = 0;
}
static void bputs(Buf *b, const char *s) { bput(b, s, strlen(s)); }
static void bfmt(Buf *b, const char *fmt, ...) {
    char tmp[512]; va_list ap; va_start(ap, fmt); int n = vsnprintf(tmp, sizeof tmp, fmt, ap); va_end(ap);
    if (n >= (int)sizeof tmp) { char *big = xmalloc((size_t)n + 1); va_start(ap, fmt); vsnprintf(big, (size_t)n + 1, fmt, ap); va_end(ap); bput(b, big, (size_t)n); free(big); }
    else bput(b, tmp, (size_t)n);
}
static V bval(Buf *b) { V v = zv_strn(b->d ? b->d : "", (int64_t)b->n); free(b->d); return v; }

/* ───────── formatowanie liczb zmiennoprzecinkowych (jak Rust `{}` / fmt_float) ───────── */
static void fmt_float(Buf *b, double f) {
    if (isnan(f)) { bputs(b, "NaN"); return; }
    if (isinf(f)) { bputs(b, f > 0 ? "Infinity" : "-Infinity"); return; }
    if (f == floor(f) && fabs(f) < 1e15) { bfmt(b, "%.1f", f); return; }
    /* najkrótsza reprezentacja round-trip, zapis pozycyjny (bez wykładnika) */
    char e[64]; int p;
    for (p = 0; p < 17; p++) { snprintf(e, sizeof e, "%.*e", p, f); if (strtod(e, NULL) == f) break; }
    snprintf(e, sizeof e, "%.*e", p, f);
    int neg = e[0] == '-'; const char *q = e + neg;
    char digits[40]; int nd = 0;
    for (; *q && *q != 'e'; q++) if (*q != '.') digits[nd++] = *q;
    int ex = atoi(q + 1);
    if (neg) bputs(b, "-");
    int point = ex + 1;      /* pozycja przecinka względem początku cyfr */
    if (point <= 0) { bputs(b, "0."); for (int i = 0; i < -point; i++) bputs(b, "0"); bput(b, digits, (size_t)nd); }
    else if (point >= nd) { bput(b, digits, (size_t)nd); for (int i = nd; i < point; i++) bputs(b, "0"); }
    else { bput(b, digits, (size_t)point); bputs(b, "."); bput(b, digits + point, (size_t)(nd - point)); }
}

static void dump_str(Buf *b, ZStr *s) {
    bputs(b, "\"");
    for (int64_t i = 0; i < s->len; i++) {
        unsigned char c = (unsigned char)s->d[i];
        if (c == '"') bputs(b, "\\\""); else if (c == '\\') bputs(b, "\\\\");
        else if (c == '\n') bputs(b, "\\n"); else if (c == '\r') bputs(b, "\\r"); else if (c == '\t') bputs(b, "\\t");
        else if (c == 0) bputs(b, "\\0");
        else if (c < 0x20 || c == 0x7f) bfmt(b, "\\u{%x}", c);
        else bput(b, (char *)&c, 1);
    }
    bputs(b, "\"");
}

static void text_into(Buf *b, V v, int dumpmode);
static void dump_into(Buf *b, V v) { text_into(b, v, 1); }

static void text_into(Buf *b, V v, int dumpmode) {
    switch (v.tag) {
        case ZS_NULL: bputs(b, "null"); break;
        case ZS_BOOL: bputs(b, v.u.i ? "true" : "false"); break;
        case ZS_INT: bfmt(b, "%lld", (long long)v.u.i); break;
        case ZS_FLOAT: fmt_float(b, v.u.f); break;
        case ZS_STR: if (dumpmode) dump_str(b, v.u.s); else bput(b, v.u.s->d, (size_t)v.u.s->len); break;
        case ZS_ARRAY: {
            ZArr *a = v.u.a; int seq = 1;
            for (int64_t i = 0; i < a->n; i++) if (!(a->keys[i].tag == ZS_INT && a->keys[i].u.i == i)) { seq = 0; break; }
            bputs(b, "[");
            for (int64_t i = 0; i < a->n; i++) {
                if (i) bputs(b, ", ");
                if (!seq) { if (a->keys[i].tag == ZS_INT) bfmt(b, "%lld", (long long)a->keys[i].u.i); else dump_str(b, a->keys[i].u.s); bputs(b, " => "); }
                dump_into(b, a->vals[i]);
            }
            bputs(b, "]"); break;
        }
        case ZS_OBJ: bputs(b, "<object "); bputs(b, obj_canon(v.u.p)->cls->d); bputs(b, ">"); break;
        case ZS_FN: bputs(b, "<function>"); break;
        default: bputs(b, v.tag == ZS_EXC ? (v.u.x->kind ? "<object Error>" : "<object Exception>") : "<object>"); break;
    }
}
static V to_text(V v) { if (v.tag == ZS_STR) return v; Buf b = {0}; text_into(&b, v, 0); return bval(&b); }

int zv_truthy(V v) {
    switch (v.tag) {
        case ZS_NULL: return 0; case ZS_BOOL: case ZS_INT: return v.u.i != 0; case ZS_FLOAT: return v.u.f != 0.0;
        case ZS_STR: return !(v.u.s->len == 0 || (v.u.s->len == 1 && v.u.s->d[0] == '0'));
        case ZS_ARRAY: return v.u.a->n > 0; default: return 1;
    }
}

/* jak String::from_utf8_lossy: każda maksymalna niepoprawna podsekwencja -> U+FFFD */

/* ───────── wyjątki ───────── */
V zv_exc_new(int kind, V msg) { ZExc *x = gc_alloc_scan(sizeof *x); x->kind = kind; x->msg = msg; x->line = 0; V v; v.tag = ZS_EXC; v.u.x = x; return v; }
static V obj_field(V o, const char *name);           /* null gdy brak */
static void obj_set_field(V o, const char *name, V v);
V (*zs_uncaught_hook)(V) = 0;   /* tryb z: formatowanie nieobsłużonego wyjątku w Z# (zs_ops_uncaught), rejestrowane w main */
void zs_reraise(V exc) {
    if (!zs_h) {
        fflush(stdout);
        { static int in_hook = 0; if (zs_uncaught_hook && !in_hook) { in_hook = 1; V r = zs_uncaught_hook(exc); if (r.tag == ZS_BOOL && r.u.i) exit(1); } }
        if (exc.tag == ZS_OBJ) {
            V m = to_text(obj_field(exc, "message")); V ln = obj_field(exc, "line");
            fprintf(stderr, "Nieobsłużony wyjątek %s: %s (linia %lld)\n", zv_tn(exc), m.u.s->d, (long long)(ln.tag == ZS_INT ? ln.u.i : 0));
            exit(1);
        }
        V m = to_text(exc.u.x->msg);
        fprintf(stderr, "Nieobsłużony wyjątek %s: %s (linia %lld)\n", exc.u.x->kind ? "Error" : "Exception", m.u.s->d, (long long)exc.u.x->line);
        exit(1);
    }
    { ZsHandler *h = zs_h; V e = exc; if (e.tag >= ZS_STR) e = zm_prom(e, h->depth); zs_cur_exc = e; zm_unwind(h->depth); longjmp(h->jb, 1); }
}
void zs_raise(V exc) {
    if (exc.tag == ZS_OBJ) { V ln = obj_field(exc, "line"); if (ln.tag != ZS_INT || ln.u.i == 0) obj_set_field(exc, "line", zv_int(zs_line)); zs_reraise(exc); }
    if (exc.u.x->line == 0) exc.u.x->line = zs_line; zs_reraise(exc); }
void zs_die(const char *fmt, ...) {
    char tmp[1024]; va_list ap; va_start(ap, fmt); vsnprintf(tmp, sizeof tmp, fmt, ap); va_end(ap);
    V e = zv_exc_new(1, zv_str(tmp)); e.u.x->line = zs_line; zs_reraise(e);
}

/* ───────── tablice ───────── */
static uint64_t hash_key(V k) {
    if (k.tag == ZS_INT) { uint64_t x = (uint64_t)k.u.i; x ^= x >> 33; x *= 0xff51afd7ed558ccdULL; x ^= x >> 33; return x; }
    uint64_t h = 1469598103934665603ULL; for (int64_t i = 0; i < k.u.s->len; i++) { h ^= (unsigned char)k.u.s->d[i]; h *= 1099511628211ULL; } return h;
}
static int key_eq(V a, V b) {
    if (a.tag != b.tag) return 0;
    if (a.tag == ZS_INT) return a.u.i == b.u.i;
    return a.u.s->len == b.u.s->len && memcmp(a.u.s->d, b.u.s->d, (size_t)a.u.s->len) == 0;
}
static ZArr *arr_alloc(int64_t cap) {
    ZArr *a = gc_alloc_scan(sizeof *a); a->rc = 1; a->n = 0; a->next = 0; a->cap = cap < 4 ? 4 : cap;
    a->keys = gc_alloc_scan(sizeof(V) * (size_t)a->cap); a->vals = gc_alloc_scan(sizeof(V) * (size_t)a->cap);
    a->idx = NULL; a->icap = 0; return a;
}
static void arr_reindex(ZArr *a) {
    int64_t want = 16; while (want < a->cap * 2) want <<= 1;
    zm_free(a->idx); a->icap = want; a->idx = zm_alloc_at(zm_level(a), sizeof(int32_t) * (size_t)want, 0); memset(a->idx, 0, sizeof(int32_t) * (size_t)want);
    for (int64_t i = 0; i < a->n; i++) { uint64_t h = hash_key(a->keys[i]) & (uint64_t)(want - 1); while (a->idx[h]) h = (h + 1) & (uint64_t)(want - 1); a->idx[h] = (int32_t)(i + 1); }
}
static int64_t arr_find(ZArr *a, V k) {
    if (a->n <= 8) { for (int64_t i = 0; i < a->n; i++) if (key_eq(a->keys[i], k)) return i; return -1; }
    if (!a->idx) arr_reindex(a);
    uint64_t m = (uint64_t)(a->icap - 1), h = hash_key(k) & m;
    while (a->idx[h]) { int64_t i = a->idx[h] - 1; if (key_eq(a->keys[i], k)) return i; h = (h + 1) & m; }
    return -1;
}
static void arr_put(ZArr *a, V k, V v) {
    v = zm_bar(v, a); k = zm_bar(k, a);
    int64_t i = arr_find(a, k);
    if (i >= 0) { a->vals[i] = v; return; }
    if (a->n == a->cap) { { int64_t oc = a->cap; a->cap *= 2; uint32_t lv = zm_level(a); a->keys = zm_grow(lv, a->keys, sizeof(V) * (size_t)oc, sizeof(V) * (size_t)a->cap); a->vals = zm_grow(lv, a->vals, sizeof(V) * (size_t)oc, sizeof(V) * (size_t)a->cap); } if (a->idx) arr_reindex(a); }
    a->keys[a->n] = k; a->vals[a->n] = v; a->n++;
    if (k.tag == ZS_INT && k.u.i >= a->next) a->next = k.u.i == INT64_MAX ? INT64_MAX : k.u.i + 1;  /* bez przepełnienia (UB) przy kluczu INT64_MAX */
    if (a->idx) {
        if (a->n * 2 > a->icap) arr_reindex(a);
        else { uint64_t m = (uint64_t)(a->icap - 1), h = hash_key(k) & m; while (a->idx[h]) h = (h + 1) & m; a->idx[h] = (int32_t)a->n; }
    }
}
static V mkarr(ZArr *a) { V v; v.tag = ZS_ARRAY; v.u.a = a; return v; }
V zv_arr_new(int64_t cap) { return mkarr(arr_alloc(cap)); }
int64_t zs_array_len(V a) { return a.tag == ZS_ARRAY ? a.u.a->n : 0; }
V zv_dup(V v) { if (v.tag == ZS_ARRAY) v.u.a->rc++; return v; }
static ZArr *arr_copy(ZArr *o) {
    ZArr *a = arr_alloc(o->n); memcpy(a->keys, o->keys, sizeof(V) * (size_t)o->n); memcpy(a->vals, o->vals, sizeof(V) * (size_t)o->n);
    for (int64_t i = 0; i < o->n; i++) if (a->vals[i].tag == ZS_ARRAY) a->vals[i].u.a->rc++;
    a->n = o->n; a->next = o->next; return a;
}
V zv_wr(V v) {
    if (v.tag == ZS_NULL) return zv_arr_new(4);
    if (v.tag != ZS_ARRAY) zs_die("nie można indeksować wartości typu %s przy zapisie", zv_tn(v));
    if (v.u.a->rc > 1) { v.u.a->rc--; return mkarr(arr_copy(v.u.a)); }
    return v;
}
/* zapis do zagnieżdżonej tablicy: kopia (rc>1) albo nowa tablica (null) powstaje w arenie WŁAŚCICIELA, więc bariera zapisu przy
 * zv_set nie podmieni jej na głęboką kopię (wtedy kolejny zapis przez wskaźnik `v` trafiałby do osieroconej tablicy). */
V zv_wr_in(V v, V owner) {
    uint32_t save = zm_tgt;
    if (owner.tag == ZS_ARRAY) { uint32_t lv = zm_level(owner.u.a); if (lv < zm_tgt) zm_tgt = lv; }
    V r = zv_wr(v);
    zm_tgt = save;
    return r;
}
static V norm_key(V k) {
    switch (k.tag) {
        case ZS_INT: return k;
        case ZS_BOOL: return zv_int(k.u.i);
        case ZS_FLOAT: if (k.u.f == floor(k.u.f) && isfinite(k.u.f)) return zv_int((int64_t)k.u.f); break;
        case ZS_STR: {
            const char *s = k.u.s->d; int64_t n = k.u.s->len, i = 0;
            if (n > 0 && n <= 20) {
                if (s[0] == '-') i = 1;
                if (i < n && ((s[i] != '0') || n == i + 1) && !(i == 1 && s[1] == '0')) {
                    int ok = 1; for (int64_t j = i; j < n; j++) if (s[j] < '0' || s[j] > '9') { ok = 0; break; }
                    if (ok) { errno = 0; char *e; long long x = strtoll(s, &e, 10); if (!errno && *e == 0) return zv_int(x); }
                }
            }
            return k;
        }
    }
    zs_die("niepoprawny klucz tablicy typu %s", zv_tn(k));
}
void zv_append(V a, V v) { arr_put(a.u.a, zv_int(a.u.a->next), v); }
void zv_set(V a, V k, V v) {
    if (a.tag != ZS_ARRAY) zs_die("nie można indeksować wartości typu %s przy zapisie", zv_tn(a));
    arr_put(a.u.a, norm_key(k), v);
}
static V index_impl(V a, V k, int quiet) {
    if (a.tag == ZS_ARRAY) {
        V nk = norm_key(k); int64_t i = arr_find(a.u.a, nk);
        if (i >= 0) return a.u.a->vals[i];
        if (quiet) return zv_null();
        Buf b = {0}; if (nk.tag == ZS_INT) bfmt(&b, "%lld", (long long)nk.u.i); else dump_str(&b, nk.u.s);
        zs_die("brak klucza %s", b.d);
    }
    if (a.tag == ZS_STR) {
        if (k.tag != ZS_INT) zs_die("indeks tekstu musi być liczbą całkowitą");
        int64_t len = a.u.s->len, i = k.u.i < 0 ? len + k.u.i : k.u.i;
        if (i < 0 || i >= len) { if (quiet) return zv_null(); zs_die("indeks %lld poza zakresem tekstu (długość %lld)", (long long)i, (long long)len); }
        unsigned char c = (unsigned char)a.u.s->d[i];
        if ((c & 0xC0) == 0x80) { if (quiet) return zv_null(); zs_die("indeks %lld wskazuje środek znaku UTF-8", (long long)i); }
        int64_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; if (i + n > len) n = len - i;
        return zv_strn(a.u.s->d + i, n);
    }
    if (a.tag == ZS_NULL) { if (quiet) return zv_null(); zs_die("indeksowanie wartości null"); }
    zs_die("typ %s nie obsługuje indeksowania", zv_tn(a));
}
V zv_index(V a, V k) { return index_impl(a, k, 0); }
V zv_index_opt(V a, V k) { return index_impl(a, k, 1); }
V zv_get_raw(V a, int64_t i) { return a.u.a->vals[i]; }
V zv_key_at(V a, int64_t i) { return a.u.a->keys[i]; }

/* ───────── porównania i operatory ───────── */
static double as_f(V v) { return v.tag == ZS_INT ? (double)v.u.i : v.u.f; }
static int isnum(V v) { return v.tag == ZS_INT || v.tag == ZS_FLOAT; }
int zv_ident(V a, V b) {
    if (a.tag != b.tag) return 0;
    switch (a.tag) {
        case ZS_NULL: return 1; case ZS_BOOL: case ZS_INT: return a.u.i == b.u.i; case ZS_FLOAT: return a.u.f == b.u.f;
        case ZS_STR: return a.u.s->len == b.u.s->len && memcmp(a.u.s->d, b.u.s->d, (size_t)a.u.s->len) == 0;
        case ZS_ARRAY:
            if (a.u.a == b.u.a) return 1; if (a.u.a->n != b.u.a->n) return 0;
            for (int64_t i = 0; i < a.u.a->n; i++) if (!key_eq(a.u.a->keys[i], b.u.a->keys[i]) || !zv_ident(a.u.a->vals[i], b.u.a->vals[i])) return 0;
            return 1;
        case ZS_OBJ: return obj_canon(a.u.p) == obj_canon(b.u.p);
        default: return a.u.p == b.u.p;
    }
}
int zv_eq(V a, V b) { if (isnum(a) && isnum(b) && a.tag != b.tag) return as_f(a) == as_f(b); return zv_ident(a, b); }
int zv_cmp(V a, V b) {
    if (a.tag == ZS_INT && b.tag == ZS_INT) return a.u.i < b.u.i ? -1 : a.u.i > b.u.i;
    if (isnum(a) && isnum(b)) { double x = as_f(a), y = as_f(b); return x < y ? -1 : x > y; }
    if (a.tag == ZS_STR && b.tag == ZS_STR) {
        int64_t n = a.u.s->len < b.u.s->len ? a.u.s->len : b.u.s->len; int c = memcmp(a.u.s->d, b.u.s->d, (size_t)n);
        if (c) return c < 0 ? -1 : 1; return a.u.s->len < b.u.s->len ? -1 : a.u.s->len > b.u.s->len;
    }
    if (a.tag == ZS_BOOL && b.tag == ZS_BOOL) return a.u.i < b.u.i ? -1 : a.u.i > b.u.i;
    zs_die("nie można porównać %s z %s", zv_tn(a), zv_tn(b));
}
static void bad_op(const char *op, V a, V b) { zs_die("operacja %s niedostępna dla %s i %s", op, zv_tn(a), zv_tn(b)); }
V zv_add(V a, V b) {
    if (a.tag == ZS_INT && b.tag == ZS_INT) { int64_t r; if (__builtin_add_overflow(a.u.i, b.u.i, &r)) zs_die("przepełnienie liczby całkowitej"); return zv_int(r); }
    if (isnum(a) && isnum(b)) return zv_float(as_f(a) + as_f(b));
    if (a.tag == ZS_ARRAY && b.tag == ZS_ARRAY) {
        ZArr *r = arr_copy(a.u.a);
        for (int64_t i = 0; i < b.u.a->n; i++) if (arr_find(r, b.u.a->keys[i]) < 0) { if (b.u.a->vals[i].tag == ZS_ARRAY) b.u.a->vals[i].u.a->rc++; arr_put(r, b.u.a->keys[i], b.u.a->vals[i]); }
        return mkarr(r);
    }
    bad_op("Add", a, b);
}
V zv_sub(V a, V b) {
    if (a.tag == ZS_INT && b.tag == ZS_INT) { int64_t r; if (__builtin_sub_overflow(a.u.i, b.u.i, &r)) zs_die("przepełnienie liczby całkowitej"); return zv_int(r); }
    if (isnum(a) && isnum(b)) return zv_float(as_f(a) - as_f(b));
    bad_op("Sub", a, b);
}
V zv_mul(V a, V b) {
    if (a.tag == ZS_INT && b.tag == ZS_INT) { int64_t r; if (__builtin_mul_overflow(a.u.i, b.u.i, &r)) zs_die("przepełnienie liczby całkowitej"); return zv_int(r); }
    if (isnum(a) && isnum(b)) return zv_float(as_f(a) * as_f(b));
    bad_op("Mul", a, b);
}
V zv_div(V a, V b) {
    if (!(isnum(a) && isnum(b))) bad_op("Div", a, b);
    if (as_f(b) == 0.0) zs_die("dzielenie przez zero");
    if (a.tag == ZS_INT && b.tag == ZS_INT && a.u.i % b.u.i == 0) return zv_int(a.u.i / b.u.i);
    return zv_float(as_f(a) / as_f(b));
}
V zv_mod(V a, V b) {
    if (a.tag == ZS_INT && b.tag == ZS_INT) { if (b.u.i == 0) zs_die("modulo przez zero"); if (b.u.i == -1) return zv_int(0); return zv_int(a.u.i % b.u.i); }
    bad_op("Mod", a, b);
}
V zv_bitand(V a, V b) { if (a.tag == ZS_INT && b.tag == ZS_INT) return zv_int(a.u.i & b.u.i); bad_op("BitAnd", a, b); }
V zv_bitor(V a, V b)  { if (a.tag == ZS_INT && b.tag == ZS_INT) return zv_int(a.u.i | b.u.i); bad_op("BitOr", a, b); }
V zv_bitxor(V a, V b) { if (a.tag == ZS_INT && b.tag == ZS_INT) return zv_int(a.u.i ^ b.u.i); bad_op("BitXor", a, b); }
V zv_shl(V a, V b) { if (a.tag == ZS_INT && b.tag == ZS_INT) return zv_int((int64_t)((uint64_t)a.u.i << (b.u.i & 63))); bad_op("Shl", a, b); }
V zv_shr(V a, V b) { if (a.tag == ZS_INT && b.tag == ZS_INT) return zv_int(a.u.i >> (b.u.i & 63)); bad_op("Shr", a, b); }
V zv_bitnot(V a) {
    if (a.tag == ZS_INT) return zv_int(~a.u.i);
    zs_die("operator jednoargumentowy BitNot niedostępny dla %s", zv_tn(a));
}
V zv_pow(V a, V b) {
    if (a.tag == ZS_INT && b.tag == ZS_INT && b.u.i >= 0) {
        int64_t r = 1, base = a.u.i, e = b.u.i; int ovf = 0;
        while (e > 0) {
            if (e & 1) { if (__builtin_mul_overflow(r, base, &r)) { ovf = 1; break; } }
            e >>= 1; if (e && __builtin_mul_overflow(base, base, &base)) { ovf = 1; break; }
        }
        if (!ovf) return zv_int(r);
        return zv_float(pow((double)a.u.i, (double)b.u.i));
    }
    if (isnum(a) && isnum(b)) return zv_float(pow(as_f(a), as_f(b)));
    bad_op("Pow", a, b);
}
V zv_concat(V a, V b) {
    V x = to_text(a), y = to_text(b); ZStr *s = mkstr(x.u.s->len + y.u.s->len);
    memcpy(s->d, x.u.s->d, (size_t)x.u.s->len); memcpy(s->d + x.u.s->len, y.u.s->d, (size_t)y.u.s->len);
    V v; v.tag = ZS_STR; v.u.s = s; return v;
}
V zv_neg(V a) {
    if (a.tag == ZS_INT) { if (a.u.i == INT64_MIN) zs_die("przepełnienie liczby całkowitej"); return zv_int(-a.u.i); }
    if (a.tag == ZS_FLOAT) return zv_float(-a.u.f);
    zs_die("operator jednoargumentowy Neg niedostępny dla %s", zv_tn(a));
}

/* ───────── obiekty (klasy sprowadzone do funkcji przez lib/classes.zsharp) ───────── */
static V obj_field(V o, const char *name) {
    ZObj *x = obj_canon(o.u.p); int64_t i = arr_find(x->f, zv_str(name));
    return i < 0 ? zv_null() : x->f->vals[i];
}
static void obj_set_field(V o, const char *name, V v) { arr_put(obj_canon(o.u.p)->f, zv_str(name), v); }

/* odczyt pola BEZ dup: do użycia tam, gdzie wynik nie jest zatrzymywany (podstawa indeksu) — nie podbija rc, więc kolejny zapis nie kopiuje tablicy */
V b_zs_obj_peek(V o, V name);

   /* zapis bez zwiększania rc (para z take) */

/* ───────── wyjście ───────── */
void zs_init(int argc, char **argv) {
    /* ZS_ARG0: launcher (zsi) podaje ścieżkę skryptu jako argv[0], jak interpreter; zmienna nie przecieka do procesów potomnych */
    { const char *a0 = getenv("ZS_ARG0"); if (a0 && *a0 && argc > 0) { argv[0] = strdup(a0); unsetenv("ZS_ARG0"); } }
    g_argc = argc; g_argv = argv; zs_cur_exc = zv_null(); zm_init(); }
void zs_shutdown(void) { fflush(stdout); zm_report(); }
static void out_text(FILE *f, V v) { if (v.tag == ZS_STR) fwrite(v.u.s->d, 1, (size_t)v.u.s->len, f); else { Buf b = {0}; text_into(&b, v, 0); fwrite(b.d, 1, b.n, f); free(b.d); } }
void zs_echo_v(V v, int first) { if (!first) fputc(' ', stdout); out_text(stdout, v); }
void zs_echo_end(void) { fputc('\n', stdout); }
void zs_necho_v(V v) { out_text(stdout, v); }
void zs_eecho_v(V v, int first) { if (first) fflush(stdout); if (!first) fputc(' ', stderr); out_text(stderr, v); }
void zs_eecho_end(void) { fputc('\n', stderr); }
V s_exit(V code) { fflush(stdout); zm_report(); exit(code.tag == ZS_INT ? (int)code.u.i : 0); }

/* ───────── wbudowane ───────── */
static ZStr *need_s(V v, const char *f, int n) { if (v.tag != ZS_STR) zs_die("%s: argument #%d powinien być tekstem, jest %s", f, n, zv_tn(v)); return v.u.s; }
static int64_t need_i(V v, const char *f, int n) { if (v.tag != ZS_INT) zs_die("%s: argument #%d powinien być liczbą całkowitą, jest %s", f, n, zv_tn(v)); return v.u.i; }
static double need_f(V v, const char *f, int n) { if (!isnum(v)) zs_die("%s: argument #%d powinien być liczbą, jest %s", f, n, zv_tn(v)); return as_f(v); }
static ZArr *need_a(V v, const char *f, int n) { if (v.tag != ZS_ARRAY) zs_die("%s: argument #%d powinien być tablicą, jest %s", f, n, zv_tn(v)); return v.u.a; }

 
 
 

/* ───────── Unicode: wielkość liter (1:1), normalizacja NFC/NFD, klasy łączące, kategorie ─────────
 * Tablice: zs_unicode.inc (generowane z Unicode Character Database, scripts/gen-unicode-tables.zsharp).
 * Odwzorowania wieloznakowe (np. ß -> SS) są pomijane: upper/lower zmieniają tylko znaki o prostym odpowiedniku 1:1.
 * Nieprawidłowy UTF-8 jest kopiowany bez zmian. */
#ifndef ZS_NO_UCD   /* -DZS_NO_UCD: bez tablic Unicode w C (tryb z używa runtime/ucd.zsharp) */
#include "zs_unicode.inc"
#endif

#ifndef ZS_NO_UCD
static uint32_t uc_map(const uint32_t (*t)[4], int n, uint32_t cp) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (cp < t[m][0]) hi = m - 1; else if (cp > t[m][1]) lo = m + 1;
        else return ((cp - t[m][0]) % t[m][3] == 0) ? (uint32_t)(cp + t[m][2]) : cp;
    }
    return cp;
}
static V uc_case(V v, const uint32_t (*t)[4], int n, const char *fn) {
    ZStr *s = need_s(v, fn, 1); const unsigned char *d = (const unsigned char *)s->d; Buf b = {0};
    for (int64_t i = 0; i < s->len;) {
        uint32_t cp; int l = uc_dec(d, s->len, i, &cp);
        if (!l) { char ch = (char)d[i++]; bput(&b, &ch, 1); continue; }
        if (l == 1) { if (t == UC_UPPER ? (cp >= 'a' && cp <= 'z') : (cp >= 'A' && cp <= 'Z')) cp ^= 0x20; utf8_put(&b, cp); i++; continue; }
        utf8_put(&b, uc_map(t, n, cp)); i += l;
    }
    return bval(&b);
}

#endif /* ZS_NO_UCD */

#ifndef ZS_NO_UCD

static int uc_ccc(uint32_t cp) {
    if (cp < 0x300) return 0;
    int lo = 0, hi = UC_CCC_N - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (cp < UC_CCC[m][0]) hi = m - 1; else if (cp > UC_CCC[m][1]) lo = m + 1; else return (int)UC_CCC[m][2]; }
    return 0;
}
static int uc_decomp_find(uint32_t cp) {
    int lo = 0, hi = UC_DECOMP_N - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (cp < UC_DECOMP_IDX[m][0]) hi = m - 1; else if (cp > UC_DECOMP_IDX[m][0]) lo = m + 1; else return m; }
    return -1;
}
typedef struct { uint32_t *a; size_t n, cap; } CpV;
static void cpv_push(CpV *v, uint32_t c) { if (v->n == v->cap) { v->cap = v->cap ? v->cap * 2 : 64; v->a = xrealloc(v->a, v->cap * sizeof *v->a); } v->a[v->n++] = c; }
#define UC_SB 0xAC00u
#define UC_LB 0x1100u
#define UC_VB 0x1161u
#define UC_TB 0x11A7u
static void uc_decomp_cp(CpV *o, uint32_t cp) {
    if (cp >= UC_SB && cp < UC_SB + 11172) {
        uint32_t si = cp - UC_SB; cpv_push(o, UC_LB + si / 588); cpv_push(o, UC_VB + (si % 588) / 28); if (si % 28) cpv_push(o, UC_TB + si % 28); return;
    }
    int i = cp < 0xC0 ? -1 : uc_decomp_find(cp);
    if (i < 0) { cpv_push(o, cp); return; }
    for (uint32_t k = 0; k < UC_DECOMP_IDX[i][2]; k++) uc_decomp_cp(o, UC_DECOMP_DATA[UC_DECOMP_IDX[i][1] + k]);
}
static uint32_t uc_comp_pair(uint32_t a, uint32_t b) {
    if (a >= UC_LB && a < UC_LB + 19 && b >= UC_VB && b < UC_VB + 21) return UC_SB + ((a - UC_LB) * 21 + (b - UC_VB)) * 28;
    if (a >= UC_SB && a < UC_SB + 11172 && (a - UC_SB) % 28 == 0 && b > UC_TB && b < UC_TB + 28) return a + (b - UC_TB);
    int lo = 0, hi = UC_COMP_N - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (a < UC_COMP[m][0] || (a == UC_COMP[m][0] && b < UC_COMP[m][1])) hi = m - 1;
        else if (a > UC_COMP[m][0] || b > UC_COMP[m][1]) lo = m + 1;
        else return UC_COMP[m][2];
    }
    return 0;
}

#endif /* ZS_NO_UCD */

 
 

 

 
 
 

/* ───────── moduły ───────── */

/* System.resolveImport(["a","b"], katalog): jak stage0 — katalog, cwd, ZS_PATH; "Workspace.x" przez Z#.toml (wpis `x = "ścieżka"`) w katalogu lub jego rodzicach (także w ./Z-Sharp) */

/* ───────── pomocniki dla backendu LLVM ───────── */
V zl_float_lit(const char *s) { return zv_float(strtod(s, NULL)); }
void zl_try_enter(ZsHandler *h) { zs_try_push(h); }
void zl_try_leave(ZsHandler *h) { zs_h = h->prev; }
V zl_cur_exc(void) { return zs_cur_exc; }
void zl_foreach_die(V it) { zs_die("foreach wymaga tablicy, jest %s", zv_tn(it)); }
V zl_undef_var(const char *name) { zs_die("niezdefiniowana zmienna $%s", name); return zv_null(); }

/* ───────── rozszerzenia systemowe (Std.Os / Std.Time / Std.Net) ───────── */
extern char **environ;

/* M4: System.gc() wymusza kolekcję; System.gcStats() -> ["collections","allocated","freed","live","heap","peak"] (bajty) */
   /* ZAMM nie ma kolekcji: pamięć wraca z końcem ramki (nic do wymuszenia) */

/* System.stdinRead(n): blokujący odczyt do n bajtów ze stdin (>= 1 bajt, "" na EOF) — dla protokołów ramkowanych (LSP) */

 
  

/* ── most do LLVM-C (libzsllvm.so, runtime/llvm/zsllvm.c): ładowany dynamicznie, więc zs_rt nie zależy od LLVM ──
 * Z# woła te funkcje przez `extern "c"` (zsc-main/src/llvmapi.zsharp). Brak biblioteki => zs_llvm_open zwraca 0. */
#include <dlfcn.h>
static void *zl_h;
static const char *(*zl_version)(void);
static const char *(*zl_triple)(void);
static const char *(*zl_error)(void);
static const char *(*zl_emit)(const char *, const char *, int64_t, int64_t, const char *);
static int64_t (*zl_jit)(const char *, const char *, const char *);
int64_t zs_llvm_open(const char *path) {
    if (zl_h) return 1;
    void *h = dlopen(path && *path ? path : "libzsllvm.so", RTLD_NOW | RTLD_LOCAL);
    if (!h) return 0;
    zl_version = (const char *(*)(void))dlsym(h, "zsllvm_version");
    zl_triple = (const char *(*)(void))dlsym(h, "zsllvm_triple");
    zl_error = (const char *(*)(void))dlsym(h, "zsllvm_error");
    zl_emit = (const char *(*)(const char *, const char *, int64_t, int64_t, const char *))dlsym(h, "zsllvm_emit");
    zl_jit = (int64_t (*)(const char *, const char *, const char *))dlsym(h, "zsllvm_jit");
    if (!zl_version || !zl_triple || !zl_error || !zl_emit || !zl_jit) { dlclose(h); return 0; }
    zl_h = h;
    return 1;
}
const char *zs_llvm_version(void) { return zl_h ? zl_version() : 0; }
const char *zs_llvm_triple(void) { return zl_h ? zl_triple() : 0; }
const char *zs_llvm_error(void) { return zl_h ? zl_error() : "libzsllvm nie jest załadowana"; }
const char *zs_llvm_emit(const char *ll, const char *triple, int64_t level, int64_t kind, const char *out) { return zl_h ? zl_emit(ll, triple, level, kind, out) : "libzsllvm nie jest załadowana"; }
int64_t zs_llvm_jit(const char *ll, const char *rtobj, const char *args) { return zl_h ? zl_jit(ll, rtobj, args) : -100; }

/* zadania i kanały: harmonogram w runtime/z/task.zsharp, tu tylko współprogramy */
#include <ucontext.h>
enum { TS_FREE, TS_RUN, TS_WAIT, TS_DONE, TS_FAIL };
#define TS_STACK ((size_t)1 << 20)
static V (*g_callfn)(V, V);
void zs_task_register(V (*fn)(V, V)) { g_callfn = fn; }

static V ts_persist(V v) {
    if (v.tag >= ZS_STR) { if (v.tag == ZS_OBJ) v.u.p = obj_canon(v.u.p); if (zm_level(v.u.p) > 0) v = zm_prom(v, 0); }
    return v;
}

/* bieżące zadanie już ustawiło st (TS_RUN dla yield, TS_WAIT + wk dla czekania); wybiera następne gotowe i przełącza;
 * wraca, gdy bieżące zadanie jest znów gotowe */

/* ───────── Współprogramy (rdzeń) pod Task/Channel w Z# (runtime/z/task.zsharp) ─────────
 * Model asymetryczny: Raw.coNew tworzy współprogram (własny stos C + własny stos aren ZAMM), Raw.coResume(id) wchodzi do niego ze stosu głównego,
 * a Raw.coYield() (z wnętrza) albo koniec funkcji oddaje sterowanie wznawiającemu. Cała polityka (stany, kolejka gotowych, czasomierze, kanały,
 * zakleszczenia) jest w Z#; tu zostaje wyłącznie przełączanie kontekstu wraz ze stanem ZAMM i obsługi wyjątków (jak ts_save/ts_load wyżej). */
typedef struct ZCo {
    int64_t id; int done; ucontext_t ctx; char *stk; size_t stk_sz;
    ZmArena *ar; uint32_t cap, depth, tgt; ZsHandler *h; V cur_exc; int64_t line;
    V fn, args, result, exc; struct ZCo *resumer;
} ZCo;
static ZCo **g_co; static int64_t g_nco, g_cocap; static ZCo g_co_main, *g_co_cur;
static void co_init(void) {
    if (g_co_cur) return;
    if (!zm_inited) zm_init();
    g_cocap = 16; g_co = calloc((size_t)g_cocap, sizeof *g_co); if (!g_co) zm_oom();
    g_co_main.id = 0; g_co[0] = &g_co_main; g_nco = 1; g_co_cur = &g_co_main;
}
static void co_save(ZCo *t) { t->ar = zm_ar; t->cap = zm_cap; t->depth = zs_depth; t->tgt = zm_tgt; t->h = zs_h; t->cur_exc = zs_cur_exc; t->line = zs_line; }
static void co_load(ZCo *t) { zm_ar = t->ar; zm_cap = t->cap; zs_depth = t->depth; zm_tgt = t->tgt; zs_h = t->h; zs_cur_exc = t->cur_exc; zs_line = t->line; }
static ZCo *co_of(V h, const char *f) {
    if (h.tag != ZS_INT || h.u.i < 1 || h.u.i >= g_nco) zs_die("%s: zły numer współprogramu", f);
    return g_co[h.u.i];
}
static void co_entry(void) {
    ZCo *t = g_co_cur; ZsHandler h; volatile int ok = 0;
    zs_try_push(&h);
    if (setjmp(h.jb) == 0) { V r = g_callfn(t->fn, t->args); t->result = ts_persist(r); ok = 1; zs_h = h.prev; }
    else { t->exc = ts_persist(zs_cur_exc); }
    t->done = ok ? 1 : 2;
    ZCo *to = t->resumer; co_save(t); g_co_cur = to; co_load(to); swapcontext(&t->ctx, &to->ctx); abort();
}
V m_Raw_coNew(V fn, V args) {
    co_init();
    if (!g_callfn) zs_die("Task.spawn: brak dyspozytora wywołań (program nie używa wartości wywoływalnych)");
    ZCo *t = calloc(1, sizeof *t); if (!t) zm_oom();
    if (g_nco == g_cocap) { g_cocap *= 2; g_co = realloc(g_co, (size_t)g_cocap * sizeof *g_co); if (!g_co) zm_oom(); }
    t->id = g_nco; g_co[g_nco++] = t;
    t->fn = ts_persist(fn); t->args = ts_persist(args);
    t->stk_sz = TS_STACK; t->stk = mmap(NULL, t->stk_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_STACK, -1, 0);
    if (t->stk == MAP_FAILED) zs_die("Task.spawn: brak pamięci na stos zadania");
    t->cap = 64; t->ar = calloc(t->cap, sizeof *t->ar); if (!t->ar) zm_oom();
    getcontext(&t->ctx); t->ctx.uc_stack.ss_sp = t->stk; t->ctx.uc_stack.ss_size = t->stk_sz; t->ctx.uc_link = NULL;
    makecontext(&t->ctx, co_entry, 0);
    return zv_int(t->id);
}
/* wchodzi do współprogramu; wraca przy yield (0), po zakończeniu (1) albo po wyjątku (2) */
V m_Raw_coResume(V id) {
    co_init(); ZCo *t = co_of(id, "Raw.coResume");
    if (t->done) return zv_int(t->done);
    if (g_co_cur != &g_co_main) zs_die("Raw.coResume: wznawiać wolno tylko ze stosu głównego");
    ZCo *from = g_co_cur; t->resumer = from; co_save(from); g_co_cur = t; co_load(t);
    swapcontext(&from->ctx, &t->ctx);
    return zv_int(t->done);
}
V m_Raw_coYield(void) {
    co_init(); ZCo *me = g_co_cur; if (me == &g_co_main) zs_die("Raw.coYield: brak współprogramu do oddania sterowania");
    ZCo *to = me->resumer; co_save(me); g_co_cur = to; co_load(to);
    swapcontext(&me->ctx, &to->ctx);
    return zv_null();
}
V m_Raw_coCur(void) { co_init(); return zv_int(g_co_cur->id); }
V m_Raw_coResult(V id) { co_init(); return co_of(id, "Raw.coResult")->result; }
V m_Raw_coExc(V id) { co_init(); return co_of(id, "Raw.coExc")->exc; }
V m_Raw_coFree(V id) {
    co_init(); ZCo *t = co_of(id, "Raw.coFree");
    if (t->done && t != g_co_cur && t->stk) {
        for (uint32_t d = 1; d < t->cap; d++) if (t->ar[d].chunks || t->ar[d].large) zm_release(&t->ar[d]);
        munmap(t->stk, t->stk_sz); t->stk = NULL; free(t->ar); t->ar = NULL;
    }
    return zv_null();
}

#include <dlfcn.h>

/* ───────── Raw: surowa pamięć i wywołania systemowe (fundament runtime'u w Z#, faza 2 planu docs/RUNTIME.md) ─────────
 * Adresy to zwykłe liczby całkowite Z#. Moduł jest „unsafe”: zły adres kończy się SIGSEGV; chroni tylko przed adresami < 4096
 * (wskaźnik zerowy). Raw.syscall na Linux x86-64 i aarch64 wykonuje instrukcję systemową bez libc; gdzie indziej wraca do syscall(3).
 * Wynik Raw.syscall jak w jądrze: wartość >= 0 albo -errno (-4095..-1). */
#if defined(__linux__) && !(defined(__x86_64__) || defined(__aarch64__))
#include <sys/syscall.h>
#endif
static void *raw_ptr(V a, const char *fn, int pos) {
    int64_t x = need_i(a, fn, pos);
    if (x >= 0 && x < 4096) zs_die("%s: adres %lld jest poza zakresem (wskaźnik zerowy)", fn, (long long)x);
    return (void *)(intptr_t)x;
}
int64_t zi_slow_i(V v, const char *fn, int pos) { return need_i(v, fn, pos); }
void *zi_slow_p(V a, const char *fn) { return raw_ptr(a, fn, 1); }
double zi_slow_f(V v, const char *fn, int pos) { return need_f(v, fn, pos); }
V m_Raw_alloc(V n) {
    int64_t m = need_i(n, "Raw.alloc", 1);
    if (m < 0 || m > ((int64_t)1 << 40)) zs_die("Raw.alloc: zły rozmiar %lld", (long long)m);
    void *p = calloc(1, m ? (size_t)m : 1); if (!p) zs_die("Raw.alloc: brak pamięci (%lld B)", (long long)m);
    return zv_int((int64_t)(intptr_t)p);
}
V m_Raw_free(V p) { int64_t x = need_i(p, "Raw.free", 1); if (x != 0) free((void *)(intptr_t)x); return zv_null(); }
V m_Raw_load8(V a) { uint8_t t; memcpy(&t, raw_ptr(a, "Raw.load8", 1), 1); return zv_int(t); }
V m_Raw_load16(V a) { uint16_t t; memcpy(&t, raw_ptr(a, "Raw.load16", 1), 2); return zv_int(t); }
V m_Raw_load32(V a) { uint32_t t; memcpy(&t, raw_ptr(a, "Raw.load32", 1), 4); return zv_int(t); }
V m_Raw_load32s(V a) { int32_t t; memcpy(&t, raw_ptr(a, "Raw.load32s", 1), 4); return zv_int(t); }
V m_Raw_load64(V a) { int64_t t; memcpy(&t, raw_ptr(a, "Raw.load64", 1), 8); return zv_int(t); }
V m_Raw_loadf(V a) { double t; memcpy(&t, raw_ptr(a, "Raw.loadf", 1), 8); return zv_float(t); }
V m_Raw_store8(V a, V v) { uint8_t t = (uint8_t)need_i(v, "Raw.store8", 2); memcpy(raw_ptr(a, "Raw.store8", 1), &t, 1); return zv_null(); }
V m_Raw_store16(V a, V v) { uint16_t t = (uint16_t)need_i(v, "Raw.store16", 2); memcpy(raw_ptr(a, "Raw.store16", 1), &t, 2); return zv_null(); }
V m_Raw_store32(V a, V v) { uint32_t t = (uint32_t)need_i(v, "Raw.store32", 2); memcpy(raw_ptr(a, "Raw.store32", 1), &t, 4); return zv_null(); }
V m_Raw_store64(V a, V v) { int64_t t = need_i(v, "Raw.store64", 2); memcpy(raw_ptr(a, "Raw.store64", 1), &t, 8); return zv_null(); }
V m_Raw_storef(V a, V v) { double t = need_f(v, "Raw.storef", 2); memcpy(raw_ptr(a, "Raw.storef", 1), &t, 8); return zv_null(); }
V m_Raw_bits(V f) { double d = need_f(f, "Raw.bits", 1); int64_t t; memcpy(&t, &d, 8); return zv_int(t); }
V m_Raw_fromBits(V i) { int64_t t = need_i(i, "Raw.fromBits", 1); double d; memcpy(&d, &t, 8); return zv_float(d); }
V m_Raw_copy(V dst, V src, V n) {
    int64_t m = need_i(n, "Raw.copy", 3); if (m < 0) zs_die("Raw.copy: ujemna długość");
    if (m > 0) memmove(raw_ptr(dst, "Raw.copy", 1), raw_ptr(src, "Raw.copy", 2), (size_t)m);
    return zv_null();
}
V m_Raw_fill(V a, V b, V n) {
    int64_t m = need_i(n, "Raw.fill", 3); if (m < 0) zs_die("Raw.fill: ujemna długość");
    if (m > 0) memset(raw_ptr(a, "Raw.fill", 1), (int)(need_i(b, "Raw.fill", 2) & 255), (size_t)m);
    return zv_null();
}
/* arytmetyka modulo 2^64 i przesunięcie logiczne: `+ - *` w Z# sprawdzają przepełnienie, a haszowanie i miksowanie bitów go wymaga */
V m_Raw_addw(V a, V b) { return zv_int((int64_t)((uint64_t)need_i(a, "Raw.addw", 1) + (uint64_t)need_i(b, "Raw.addw", 2))); }
V m_Raw_subw(V a, V b) { return zv_int((int64_t)((uint64_t)need_i(a, "Raw.subw", 1) - (uint64_t)need_i(b, "Raw.subw", 2))); }
V m_Raw_mulw(V a, V b) { return zv_int((int64_t)((uint64_t)need_i(a, "Raw.mulw", 1) * (uint64_t)need_i(b, "Raw.mulw", 2))); }
/* dzielenie i reszta całkowite z obcięciem do zera (jak `/` i `%` w C); dzielnik 0 i INT64_MIN / -1 to błąd */
V m_Raw_divs(V a, V b) { int64_t x = need_i(a, "Raw.divs", 1), y = need_i(b, "Raw.divs", 2); if (y == 0 || (y == -1 && x == INT64_MIN)) zs_die("Raw.divs: niepoprawny dzielnik"); return zv_int(x / y); }
V m_Raw_mods(V a, V b) { int64_t x = need_i(a, "Raw.mods", 1), y = need_i(b, "Raw.mods", 2); if (y == 0) zs_die("Raw.mods: niepoprawny dzielnik"); return zv_int(y == -1 ? 0 : x % y); }
V m_Raw_shru(V a, V n) { return zv_int((int64_t)((uint64_t)need_i(a, "Raw.shru", 1) >> (need_i(n, "Raw.shru", 2) & 63))); }
V m_Raw_putStr(V a, V s) {   /* bajty napisu + NUL pod adres; zwraca długość w bajtach (bez NUL) */
    if (s.tag != ZS_STR) zs_die("Raw.putStr: argument #2 powinien być tekstem, jest %s", zv_tn(s));
    char *p = raw_ptr(a, "Raw.putStr", 1); memcpy(p, s.u.s->d, (size_t)s.u.s->len); p[s.u.s->len] = 0;
    return zv_int(s.u.s->len);
}
V m_Raw_getStr(V a, V n) {   /* napis z n bajtów spod adresu; n < 0 = do pierwszego NUL */
    const char *p = raw_ptr(a, "Raw.getStr", 1); int64_t m = need_i(n, "Raw.getStr", 2);
    if (m < 0) m = (int64_t)strlen(p);
    return zv_strn(p, m);
}
/* Raw.tag(v) / Raw.payload(v) / Raw.val(tag, bits): wnętrze wartości V = {tag, słowo danych} dla runtime'u pisanego w Z#
   (układ ZStr/ZArr/ZExc/ZFn/ZObj czyta się potem przez Raw.load64 spod adresu z payload; Raw.val składa V z powrotem) */
V m_Raw_tag(V v) { return zv_int(v.tag); }
V m_Raw_payload(V v) { return zv_int(v.u.i); }
/* Raw.gcAlloc(n): pamięć z areny ZAMM bieżącej ramki (jak gc_alloc_scan), wyzerowana; skanowana przez promocję, gdy wskazuje ją wartość złożona z Raw.val */
V m_Raw_gcAlloc(V n) {
    int64_t m = need_i(n, "Raw.gcAlloc", 1); if (m < 0 || m > ((int64_t)1 << 32)) zs_die("Raw.gcAlloc: zły rozmiar");
    void *p = gc_alloc_scan((size_t)(m ? m : 1)); memset(p, 0, (size_t)(m ? m : 1)); return zv_int((int64_t)(intptr_t)p);
}
/* Raw.raise(v): zs_raise (wyjątek lub obiekt Throwable) — dla throw/getMessage przepisanych na Z# (runtime/z/value.zsharp) */
V m_Raw_raise(V x) { zs_raise(x); }
/* Raw.stat(i): liczniki areny ZAMM dla System.gcStats w Z#: 0 allocated, 1 freed, 2 live, 3 heap, 4 peak, 5 promoted, 6 frames, 7 depth */
V m_Raw_stat(V i) {
    switch (need_i(i, "Raw.stat", 1)) {
        case 0: return zv_int((int64_t)zm_b_alloc);  case 1: return zv_int((int64_t)zm_b_rel);   case 2: return zv_int((int64_t)zm_live);
        case 3: return zv_int((int64_t)(zm_top * ZM_PAGE)); case 4: return zv_int((int64_t)zm_peak); case 5: return zv_int((int64_t)zm_b_prom);
        case 6: return zv_int((int64_t)zm_n_frames); case 7: return zv_int((int64_t)zs_depth);
        default: return zv_null();
    }
}
/* Raw.pin(v): kopiuje wartość do areny trwałej (poziom 0), jak ts_persist; Raw.gget(i)/Raw.gset(i, v): 16 trwałych slotów-korzeni
   (gset przypina wartość) — stan globalny runtime'u w Z# (zs_sget/zs_sset, tablice zadań i kanałów) */
static V g_roots[16];
V m_Raw_pin(V v) {
    if (v.tag >= ZS_STR) { if (v.tag == ZS_OBJ) v.u.p = obj_canon(v.u.p); if (zm_level(v.u.p) > 0) v = zm_prom(v, 0); }
    return v;
}
V m_Raw_gget(V i) { int64_t k = need_i(i, "Raw.gget", 1); if (k < 0 || k > 15) zs_die("Raw.gget: slot 0..15"); return g_roots[k]; }
V m_Raw_gset(V i, V v) { int64_t k = need_i(i, "Raw.gset", 1); if (k < 0 || k > 15) zs_die("Raw.gset: slot 0..15"); g_roots[k] = m_Raw_pin(v); return v; }
/* FFI dla runtime'u w Z#: Raw.dlopen(nazwa) → uchwyt (0 = brak), Raw.dlsym(uchwyt, nazwa) → adres (0 = brak),
   Raw.call(adres, a1..a6) → wynik całkowity (rejestr zwrotny; dla funkcji zwracających int starsze 32 bity są nieokreślone) — TLS przez libssl w Z# */
V m_Raw_dlopen(V n) { ZStr *s = need_s(n, "Raw.dlopen", 1); return zv_int((int64_t)(intptr_t)dlopen(s->d, RTLD_NOW | RTLD_GLOBAL)); }
V m_Raw_dlsym(V h, V n) { ZStr *s = need_s(n, "Raw.dlsym", 2); void *p = dlsym((void *)(intptr_t)need_i(h, "Raw.dlsym", 1), s->d); return zv_int((int64_t)(intptr_t)p); }
V m_Raw_call(V f, V a1, V a2, V a3, V a4, V a5, V a6) {
    typedef int64_t (*F6)(int64_t, int64_t, int64_t, int64_t, int64_t, int64_t);
    F6 fn = (F6)(intptr_t)need_i(f, "Raw.call", 1); if (!fn) zs_die("Raw.call: pusty adres funkcji");
    return zv_int(fn(need_i(a1, "Raw.call", 2), need_i(a2, "Raw.call", 3), need_i(a3, "Raw.call", 4), need_i(a4, "Raw.call", 5), need_i(a5, "Raw.call", 6), need_i(a6, "Raw.call", 7)));
}
/* Raw.find(tablica, klucz): pozycja klucza (po normalizacji jak w indeksowaniu) albo -1; używa indeksu haszującego tablicy (O(1) dla n > 8) */
V m_Raw_find(V a, V k) { ZArr *x = need_a(a, "Raw.find", 1); return zv_int(arr_find(x, norm_key(k))); }
V m_Raw_val(V t, V bits) {
    int64_t tg = need_i(t, "Raw.val", 1), b = need_i(bits, "Raw.val", 2);
    if (tg < ZS_NULL || tg > ZS_FN) zs_die("Raw.val: nieznany tag %lld", (long long)tg);
    V v; memset(&v, 0, sizeof v); v.tag = tg; v.u.i = b; return v;
}
V m_Raw_syscall(V nr, V a1, V a2, V a3, V a4, V a5, V a6) {
    int64_t n = need_i(nr, "Raw.syscall", 1), a = need_i(a1, "Raw.syscall", 2), b = need_i(a2, "Raw.syscall", 3), c = need_i(a3, "Raw.syscall", 4),
            d = need_i(a4, "Raw.syscall", 5), e = need_i(a5, "Raw.syscall", 6), f = need_i(a6, "Raw.syscall", 7);
    fflush(stdout);   /* bufor wyjścia runtime'u musi być oddany przed wywołaniem, które może pisać/forkować/kończyć proces */
#if defined(__linux__) && defined(__x86_64__)
    register int64_t r10 __asm__("r10") = d; register int64_t r8 __asm__("r8") = e; register int64_t r9 __asm__("r9") = f; int64_t ret;
    __asm__ volatile ("syscall" : "=a"(ret) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
    return zv_int(ret);
#elif defined(__linux__) && defined(__aarch64__)
    register int64_t x8 __asm__("x8") = n; register int64_t x0 __asm__("x0") = a; register int64_t x1 __asm__("x1") = b; register int64_t x2 __asm__("x2") = c;
    register int64_t x3 __asm__("x3") = d; register int64_t x4 __asm__("x4") = e; register int64_t x5 __asm__("x5") = f;
    __asm__ volatile ("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5) : "memory", "cc");
    return zv_int(x0);
#elif defined(__linux__)
    long r = syscall((long)n, a, b, c, d, e, f); return zv_int(r == -1 ? -(int64_t)errno : (int64_t)r);
#else
    (void)n; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; zs_die("Raw.syscall: dostępne tylko na Linuksie"); return zv_null();
#endif
}
