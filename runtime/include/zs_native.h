#ifndef ZS_NATIVE_H
#define ZS_NATIVE_H
#include <stdint.h>
#include <stddef.h>
#include <setjmp.h>
#include <stdio.h>

enum { ZS_NULL = 0, ZS_BOOL = 1, ZS_INT = 2, ZS_FLOAT = 3, ZS_STR = 4, ZS_ARRAY = 5, ZS_OBJ = 6, ZS_EXC = 7, ZS_FN = 8 };

typedef struct ZStr ZStr;
typedef struct ZArr ZArr;
typedef struct ZExc ZExc;

typedef struct V {
    int64_t tag;
    union { int64_t i; double f; ZStr *s; ZArr *a; ZExc *x; void *p; } u;
} V;

struct ZStr { int64_t len; char d[]; };
struct ZArr { int64_t rc, n, cap, next; V *keys; V *vals; int32_t *idx; int64_t icap; };
struct ZExc { int kind; /* 0 Exception, 1 Error */ V msg; int64_t line; };

typedef struct ZsHandler { struct ZsHandler *prev; uint32_t depth; jmp_buf jb; } ZsHandler;

extern ZsHandler *zs_h;
extern uint32_t zs_depth;
uint32_t zs_enter(void);            /* ZAMM: nowa arena (ramka funkcji lub iteracja pętli); zwraca jej poziom */
V zs_leave(uint32_t level, V result); /* ZAMM: zwolnienie areny ramki (i regionów pętli w niej); wynik promowany do areny wywołującego */
V zs_carry_slow(V v, uint32_t lvl);
static inline V zs_carry(V v, uint32_t lvl) { return v.tag >= ZS_STR ? zs_carry_slow(v, lvl) : v; }   /* zmienna przenoszona między iteracjami */
V zs_carry_v(V v, uint32_t lvl);
void zs_pop(uint32_t lvl);          /* wyjście z regionu pętli (zwolnienie aren głębszych niż lvl) */
uint32_t zs_cur_depth(void);
void zs_try_push(ZsHandler *h);     /* rejestruje obsługę wyjątku wraz z głębokością ramki */
extern V zs_cur_exc;
extern int64_t zs_line;
#define L(n) (zs_line = (n))

/* ── konstruktory / dostęp ── */
V zv_null(void);
V zv_bool(int b);
V zv_int(int64_t i);
V zv_float(double f);
V zv_strn(const char *p, int64_t n);
V zv_str(const char *p);
int64_t zv_i(V v);
int zv_truthy(V v);
const char *zv_tn(V v);

/* ── extern "lib": konwersje argumentów i wyników ── */
const char *zs_x_s(V v, const char *fn, int n);
int64_t zs_x_i(V v, const char *fn, int n);
double zs_x_f(V v, const char *fn, int n);
V zs_x_rs(const char *p);

/* ── tablice ── */
V zv_arr_new(int64_t cap);
int64_t zs_array_len(V a);
V zv_dup(V v);                      /* semantyka wartości: współdzielenie + kopiowanie przy zapisie */
V zv_wr(V v);                       /* tablica gotowa do zapisu (null -> [], rc>1 -> kopia) */
V zv_wr_in(V v, V owner);          /* jak zv_wr, ale kopia/nowa tablica powstaje w arenie właściciela (zapis zagnieżdżony) */
void zv_append(V a, V v);
void zv_set(V a, V k, V v);
V zv_index(V a, V k);               /* błąd gdy brak klucza */
V zv_index_opt(V a, V k);           /* null gdy brak (dla ??) */
V zv_get_raw(V a, int64_t i);
V zv_key_at(V a, int64_t i);

/* ── operatory ── */
V zv_add(V a, V b); V zv_sub(V a, V b); V zv_mul(V a, V b); V zv_div(V a, V b);
V zv_mod(V a, V b); V zv_pow(V a, V b); V zv_concat(V a, V b); V zv_neg(V a); V zv_bitnot(V a);
V zv_bitand(V a, V b); V zv_bitor(V a, V b); V zv_bitxor(V a, V b); V zv_shl(V a, V b); V zv_shr(V a, V b);
int zv_eq(V a, V b); int zv_ident(V a, V b); int zv_cmp(V a, V b);
V zv_chk(V v, const char *type, const char *what);

/* ── wyjątki ── */
V zv_exc_new(int kind, V msg);
void zs_raise(V exc) __attribute__((noreturn));
void zs_reraise(V exc) __attribute__((noreturn));
extern V (*zs_uncaught_hook)(V);
void zs_die(const char *fmt, ...) __attribute__((noreturn, format(printf, 1, 2)));
int zv_exc_is(V x, int kind);       /* kind: 0 = Exception/Throwable (każdy), 1 = Error */
V b_getmessage(V x);
V b_zs_obj_new(V); V b_zs_obj_class(V); V b_zs_obj_get(V, V); V b_zs_obj_peek(V, V); V b_zs_obj_take(V, V); V b_zs_obj_set(V, V, V); V b_zs_obj_put(V, V, V); V b_zs_no_method(V, V); V b_zs_no_class(V);
V b_throw_v(V x);

/* ── wyjście ── */
void zs_echo_v(V v, int first);  void zs_echo_end(void);
void zs_necho_v(V v);
void zs_eecho_v(V v, int first); void zs_eecho_end(void);
V s_exit(V code) __attribute__((noreturn));
void zs_init(int argc, char **argv);
void zs_shutdown(void);

/* ── wbudowane ── */
V b_count(V); V b_strlen(V); V b_typeof(V); V b_is_int(V); V b_is_float(V); V b_is_string(V); V b_is_bool(V);
V b_is_array(V); V b_is_null(V); V b_strval(V); V b_boolval(V); V b_intval(V); V b_floatval(V); V b_ord(V); V b_chr(V);
V b_contains(V, V); V b_starts_with(V, V); V b_ends_with(V, V); V b_index_of(V, V); V b_repeat(V, V);
V b_substr(V s, V a, V l, int has_len);
V b_trim(V); V b_join(V, V); V b_in_array(V, V); V b_range(V, V); V b_keys(V); V b_values(V); V b_has_key(V, V);
V b_upper(V); V b_lower(V); V b_replace(V, V, V); V b_split(V, V); V b_chars(V); V b_pad_left(V, V); V b_pad_right(V, V);
V b_pad_left3(V, V, V); V b_pad_right3(V, V, V);
V b_array_slice(V, V); V b_array_slice3(V, V, V); V b_reverse(V); V b_sort(V); V b_push(V, V); V b_dump(V);
V b_is_digit(V); V b_is_alpha(V); V b_is_alnum(V); V b_is_space(V); V b_is_hex_digit(V); V b_to_hex(V);
V b_read_line(void);
/* M3: wartości funkcyjne (domknięcia) i statyczne pola klas */
V b_zs_mkfn(V id, V cap); V b_zs_fn_id(V f); V b_zs_fn_cap(V f); V b_is_callable(V f);
V b_zs_sget(V name); V b_zs_sset(V name, V v);

/* moduły: Math / System / File / Directory / Process */
V m_Math_sqrt(V); V m_Math_floor(V); V m_Math_ceil(V); V m_Math_round(V); V m_Math_abs(V); V m_Math_min(V, V); V m_Math_max(V, V); V m_Math_pow(V, V);
V m_System_args(void); V m_System_env(V); V m_System_os(void); V m_System_architecture(void); V m_System_time(void);
V m_System_resolveImport(V, V); V m_System_cpuCount(void); V m_System_dirname(V); V m_System_version(void);
V m_File_read(V); V m_File_readBytes(V); V m_File_writeBytes(V, V); V m_File_write(V, V); V m_File_append(V, V); V m_File_exists(V); V m_File_delete(V);
V m_Directory_create(V); V m_Directory_exists(V); V m_Directory_list(V);
V m_Process_run(V, V); V m_Process_exec(V, V);
/* rozszerzenia systemowe dla Std.Os / Std.Time / Std.Net (zgodne z stage0/zs-interp/src/sys.rs) */
V m_System_setEnv(V, V); V m_System_unsetEnv(V); V m_System_environ(void); V m_System_cwd(void); V m_System_chdir(V); V m_System_pid(void);
V m_System_gc(void); V m_System_gcStats(void);
V m_Task_spawn(V, V); V m_Task_await(V); V m_Task_yield(void); V m_Task_sleep(V); V m_Task_id(void); V m_Task_done(V); V m_Task_count(void); V m_Task_cancel(V);
V m_Ucd_upper(V); V m_Ucd_lower(V); V m_Ucd_fold(V); V m_Ucd_normalize(V, V); V m_Ucd_combining(V); V m_Ucd_category(V); V m_Ucd_version(void);
V m_Channel_make(V); V m_Channel_send(V, V); V m_Channel_recv(V); V m_Channel_tryRecv(V); V m_Channel_close(V); V m_Channel_len(V); V m_Channel_isClosed(V);
void zs_task_register(V (*fn)(V, V));
V m_System_bytes(V); V m_System_fromBytes(V); V m_System_hostname(void); V m_System_nowNanos(void); V m_System_monotonic(void); V m_System_sleep(V); V m_System_stdinRead(V); V m_System_localOffset(V);
V m_File_stat(V); V m_File_rename(V, V); V m_File_realpath(V); V m_File_chmod(V, V); V m_File_symlink(V, V); V m_File_readlink(V);
V m_Directory_remove(V);
V m_Socket_tcpConnect(V, V, V); V m_Socket_tcpListen(V, V); V m_Socket_accept(V); V m_Socket_read(V, V); V m_Socket_write(V, V); V m_Socket_close(V);
V m_Socket_setTimeout(V, V); V m_Socket_udpBind(V, V); V m_Socket_sendTo(V, V, V, V); V m_Socket_recvFrom(V, V); V m_Socket_resolve(V);
V m_Socket_tlsConnect(V, V, V); V m_Socket_readBytes(V, V); V m_Socket_writeBytes(V, V);
V m_Socket_localAddr(V); V m_Socket_peerAddr(V);

/* Raw: surowa pamięć i wywołania systemowe (adresy = liczby całkowite) */
V m_Raw_alloc(V); V m_Raw_free(V); V m_Raw_load8(V); V m_Raw_load16(V); V m_Raw_load32(V); V m_Raw_load32s(V); V m_Raw_load64(V); V m_Raw_loadf(V);
V m_Raw_store8(V, V); V m_Raw_store16(V, V); V m_Raw_store32(V, V); V m_Raw_store64(V, V); V m_Raw_storef(V, V);
V m_Raw_divs(V, V); V m_Raw_mods(V, V); V m_Raw_addw(V, V); V m_Raw_subw(V, V); V m_Raw_mulw(V, V); V m_Raw_shru(V, V); V m_Raw_bits(V); V m_Raw_fromBits(V); V m_Raw_copy(V, V, V); V m_Raw_fill(V, V, V); V m_Raw_putStr(V, V); V m_Raw_getStr(V, V);
V m_Raw_tag(V); V m_Raw_payload(V); V m_Raw_val(V, V); V m_Raw_gcAlloc(V); V m_Raw_raise(V); V m_Raw_pin(V); V m_Raw_find(V, V); V m_Raw_coNew(V, V); V m_Raw_coResume(V); V m_Raw_coYield(void); V m_Raw_coCur(void); V m_Raw_coResult(V); V m_Raw_coExc(V); V m_Raw_coFree(V); V m_Raw_dlopen(V); V m_Raw_dlsym(V, V); V m_Raw_call(V, V, V, V, V, V, V); V m_Raw_gget(V); V m_Raw_gset(V, V); V m_Raw_stat(V);
V m_Raw_syscall(V, V, V, V, V, V, V);

/* pomocniki backendu LLVM */
V zl_float_lit(const char *s);
void zl_try_enter(ZsHandler *h);
void zl_try_leave(ZsHandler *h);
/* ───────── intrinsiki Raw (zi_*): emit_c wstawia je w miejsce wywołań m_Raw_* (to samo zachowanie, bez kosztu wywołania) ─────────
 * Ścieżki błędów (zły typ argumentu, adres < 4096) trafiają do zi_slow_* w zs_rt.c, które zgłaszają ten sam błąd co m_Raw_*. */
#include <string.h>
int64_t zi_slow_i(V v, const char *fn, int pos);
void *zi_slow_p(V a, const char *fn);
double zi_slow_f(V v, const char *fn, int pos);
static inline V zi_mk_i(int64_t x) { V r; r.tag = ZS_INT; r.u.i = x; return r; }
static inline V zi_mk_f(double x) { V r; r.tag = ZS_FLOAT; r.u.f = x; return r; }
static inline V zi_mk_null(void) { V r; r.tag = ZS_NULL; r.u.i = 0; return r; }
static inline int64_t zi_i(V v, const char *fn, int pos) { return __builtin_expect(v.tag != ZS_INT, 0) ? zi_slow_i(v, fn, pos) : v.u.i; }
static inline void *zi_p(V a, const char *fn) { return __builtin_expect(a.tag != ZS_INT || (uint64_t)a.u.i < 4096, 0) ? zi_slow_p(a, fn) : (void *)(intptr_t)a.u.i; }
static inline V zi_tag(V v) { return zi_mk_i(v.tag); }
static inline V zi_payload(V v) { return zi_mk_i(v.u.i); }
static inline V zi_val(V t, V bits) {
    int64_t tg = zi_i(t, "Raw.val", 1), b = zi_i(bits, "Raw.val", 2);
    if (__builtin_expect(tg < ZS_NULL || tg > ZS_FN, 0)) return m_Raw_val(t, bits);
    V v; memset(&v, 0, sizeof v); v.tag = tg; v.u.i = b; return v;
}
static inline V zi_load8(V a) { uint8_t t; memcpy(&t, zi_p(a, "Raw.load8"), 1); return zi_mk_i(t); }
static inline V zi_load16(V a) { uint16_t t; memcpy(&t, zi_p(a, "Raw.load16"), 2); return zi_mk_i(t); }
static inline V zi_load32(V a) { uint32_t t; memcpy(&t, zi_p(a, "Raw.load32"), 4); return zi_mk_i(t); }
static inline V zi_load32s(V a) { int32_t t; memcpy(&t, zi_p(a, "Raw.load32s"), 4); return zi_mk_i(t); }
static inline V zi_load64(V a) { int64_t t; memcpy(&t, zi_p(a, "Raw.load64"), 8); return zi_mk_i(t); }
static inline V zi_loadf(V a) { double t; memcpy(&t, zi_p(a, "Raw.loadf"), 8); return zi_mk_f(t); }
static inline V zi_store8(V a, V v) { uint8_t t = (uint8_t)zi_i(v, "Raw.store8", 2); memcpy(zi_p(a, "Raw.store8"), &t, 1); return zi_mk_null(); }
static inline V zi_store16(V a, V v) { uint16_t t = (uint16_t)zi_i(v, "Raw.store16", 2); memcpy(zi_p(a, "Raw.store16"), &t, 2); return zi_mk_null(); }
static inline V zi_store32(V a, V v) { uint32_t t = (uint32_t)zi_i(v, "Raw.store32", 2); memcpy(zi_p(a, "Raw.store32"), &t, 4); return zi_mk_null(); }
static inline V zi_store64(V a, V v) { int64_t t = zi_i(v, "Raw.store64", 2); memcpy(zi_p(a, "Raw.store64"), &t, 8); return zi_mk_null(); }
static inline V zi_storef(V a, V v) { double t = (v.tag == ZS_FLOAT) ? v.u.f : zi_slow_f(v, "Raw.storef", 2); memcpy(zi_p(a, "Raw.storef"), &t, 8); return zi_mk_null(); }
static inline V zi_bits(V f) { double d = (f.tag == ZS_FLOAT) ? f.u.f : zi_slow_f(f, "Raw.bits", 1); int64_t t; memcpy(&t, &d, 8); return zi_mk_i(t); }
static inline V zi_fromBits(V i) { int64_t t = zi_i(i, "Raw.fromBits", 1); double d; memcpy(&d, &t, 8); return zi_mk_f(d); }
static inline V zi_addw(V a, V b) { return zi_mk_i((int64_t)((uint64_t)zi_i(a, "Raw.addw", 1) + (uint64_t)zi_i(b, "Raw.addw", 2))); }
static inline V zi_subw(V a, V b) { return zi_mk_i((int64_t)((uint64_t)zi_i(a, "Raw.subw", 1) - (uint64_t)zi_i(b, "Raw.subw", 2))); }
static inline V zi_mulw(V a, V b) { return zi_mk_i((int64_t)((uint64_t)zi_i(a, "Raw.mulw", 1) * (uint64_t)zi_i(b, "Raw.mulw", 2))); }
static inline V zi_divs(V a, V b) { int64_t x = zi_i(a, "Raw.divs", 1), y = zi_i(b, "Raw.divs", 2); if (__builtin_expect(y == 0 || (y == -1 && x == INT64_MIN), 0)) return m_Raw_divs(a, b); return zi_mk_i(x / y); }
static inline V zi_mods(V a, V b) { int64_t x = zi_i(a, "Raw.mods", 1), y = zi_i(b, "Raw.mods", 2); if (__builtin_expect(y == 0, 0)) return m_Raw_mods(a, b); return zi_mk_i(y == -1 ? 0 : x % y); }
static inline V zi_shru(V a, V n) { return zi_mk_i((int64_t)((uint64_t)zi_i(a, "Raw.shru", 1) >> (zi_i(n, "Raw.shru", 2) & 63))); }

/* ───────── szybkie ścieżki operatorów (zi_f_*): int/float/bool/napisy inline; zwracają 0, gdy trzeba wołać wolną ścieżkę (Z#: zs_ops_*) ─────────
 * Wolna ścieżka obsługuje przepełnienia, dzielenie przez zero, tablice, typy mieszane i błędy; emit_c wstawia ją po `?:`. */
static inline V zi_mk_bool(int b) { V r; r.tag = ZS_BOOL; r.u.i = b ? 1 : 0; return r; }
#define ZI_ISNUM(v) ((v).tag == ZS_INT || (v).tag == ZS_FLOAT)
#define ZI_D(v) ((v).tag == ZS_INT ? (double)(v).u.i : (v).u.f)
#define ZI_ARITH(NAME, OP, BUILTIN) \
    static inline int NAME(V a, V b, V *o) { \
        if (a.tag == ZS_INT && b.tag == ZS_INT) { int64_t r; if (BUILTIN(a.u.i, b.u.i, &r)) return 0; *o = zi_mk_i(r); return 1; } \
        if (ZI_ISNUM(a) && ZI_ISNUM(b)) { *o = zi_mk_f(ZI_D(a) OP ZI_D(b)); return 1; } \
        return 0; }
ZI_ARITH(zi_f_add, +, __builtin_add_overflow)
ZI_ARITH(zi_f_sub, -, __builtin_sub_overflow)
ZI_ARITH(zi_f_mul, *, __builtin_mul_overflow)
static inline int zi_f_div(V a, V b, V *o) {
    if (a.tag == ZS_INT && b.tag == ZS_INT) {
        if (b.u.i == 0 || b.u.i == -1) return 0;
        if (a.u.i % b.u.i == 0) *o = zi_mk_i(a.u.i / b.u.i); else *o = zi_mk_f((double)a.u.i / (double)b.u.i);
        return 1;
    }
    if (ZI_ISNUM(a) && ZI_ISNUM(b)) { double y = ZI_D(b); if (y == 0.0) return 0; *o = zi_mk_f(ZI_D(a) / y); return 1; }
    return 0;
}
static inline int zi_f_mod(V a, V b, V *o) {
    if (a.tag == ZS_INT && b.tag == ZS_INT && b.u.i != 0 && b.u.i != -1) { *o = zi_mk_i(a.u.i % b.u.i); return 1; }
    return 0;
}
#define ZI_BIT(NAME, EXPR) static inline int NAME(V a, V b, V *o) { if (a.tag == ZS_INT && b.tag == ZS_INT) { int64_t x = a.u.i, y = b.u.i; *o = zi_mk_i(EXPR); return 1; } return 0; }
ZI_BIT(zi_f_band, x & y)
ZI_BIT(zi_f_bor, x | y)
ZI_BIT(zi_f_bxor, x ^ y)
ZI_BIT(zi_f_shl, (int64_t)((uint64_t)x << (y & 63)))
ZI_BIT(zi_f_shr, x >> (y & 63))
static inline int zi_f_neg(V a, V *o) {
    if (a.tag == ZS_INT && a.u.i != INT64_MIN) { *o = zi_mk_i(-a.u.i); return 1; }
    if (a.tag == ZS_FLOAT) { *o = zi_mk_f(-a.u.f); return 1; }
    return 0;
}
static inline int zi_f_bitnot(V a, V *o) { if (a.tag == ZS_INT) { *o = zi_mk_i(~a.u.i); return 1; } return 0; }
/* porządek: liczby (int/float jako double, NaN daje 0), napisy bajtowo (memcmp, potem długość), bool */
static inline int zi_f_cmp(V a, V b, int *c) {
    if (a.tag == ZS_INT && b.tag == ZS_INT) { *c = a.u.i < b.u.i ? -1 : (a.u.i > b.u.i ? 1 : 0); return 1; }
    if (ZI_ISNUM(a) && ZI_ISNUM(b)) { double x = ZI_D(a), y = ZI_D(b); *c = x < y ? -1 : (x > y ? 1 : 0); return 1; }
    if (a.tag == ZS_STR && b.tag == ZS_STR) {
        const char *p = (const char *)a.u.p, *q = (const char *)b.u.p; int64_t la = *(const int64_t *)p, lb = *(const int64_t *)q;
        int r = memcmp(p + 8, q + 8, (size_t)(la < lb ? la : lb));
        *c = r ? (r < 0 ? -1 : 1) : (la == lb ? 0 : (la < lb ? -1 : 1)); return 1;
    }
    if (a.tag == ZS_BOOL && b.tag == ZS_BOOL) { *c = a.u.i < b.u.i ? -1 : (a.u.i > b.u.i ? 1 : 0); return 1; }
    return 0;
}
static inline int zi_f_ident(V a, V b, int *e) {
    if (a.tag != b.tag) { *e = 0; return 1; }
    if (a.tag == ZS_INT || a.tag == ZS_BOOL) { *e = a.u.i == b.u.i; return 1; }
    if (a.tag == ZS_NULL) { *e = 1; return 1; }
    if (a.tag == ZS_FLOAT) { *e = a.u.f == b.u.f; return 1; }
    if (a.tag == ZS_STR) {
        const char *p = (const char *)a.u.p, *q = (const char *)b.u.p; int64_t la = *(const int64_t *)p;
        *e = la == *(const int64_t *)q && memcmp(p + 8, q + 8, (size_t)la) == 0; return 1;
    }
    return 0;
}
/* prawdziwość: null/bool/int inline, reszta (float, napisy, tablice, obiekty) w Z# (f_zs_ops_truthy doklejane przez linker w trybie z) */
#define zi_truthy(x) ({ V zt_ = (x); (zt_.tag == ZS_BOOL || zt_.tag == ZS_INT) ? (zt_.u.i != 0) : (zt_.tag == ZS_NULL ? 0 : (f_zs_ops_truthy(zt_).u.i != 0)); })
#define zi_truthy_c(x) ({ V zt_ = (x); (zt_.tag == ZS_BOOL || zt_.tag == ZS_INT) ? (zt_.u.i != 0) : (zt_.tag == ZS_NULL ? 0 : zv_truthy(zt_)); })
static inline int zi_f_eq(V a, V b, int *e) {
    if (ZI_ISNUM(a) && ZI_ISNUM(b)) { *e = (a.tag == b.tag) ? (a.tag == ZS_INT ? a.u.i == b.u.i : a.u.f == b.u.f) : ZI_D(a) == ZI_D(b); return 1; }
    return zi_f_ident(a, b, e);
}

/* konstruktory wartości jako makra inline w kodzie wygenerowanym (zs_rt.c definiuje ZS_RT_IMPL i zachowuje wersje zewnętrzne — używa ich też backend LLVM) */
/* akcesory pętli foreach i indeksowanie tablic z kluczami int: inline; reszta (klucze napisowe, błędy, napisy, null) w zv_index z C */
static inline int64_t zi_array_len(V a) { return a.tag == ZS_ARRAY ? a.u.a->n : 0; }
static inline V zi_get_raw(V a, int64_t i) { return a.u.a->vals[i]; }
static inline V zi_key_at(V a, int64_t i) { return a.u.a->keys[i]; }
V zv_index(V a, V k);
static inline V zi_index(V a, V k) {
    if (a.tag == ZS_ARRAY && k.tag == ZS_INT && (uint64_t)k.u.i < (uint64_t)a.u.a->n) {
        V *key = &a.u.a->keys[k.u.i];
        if (key->tag == ZS_INT && key->u.i == k.u.i) return a.u.a->vals[k.u.i];
    }
    return (zv_index)(a, k);
}

#ifndef ZS_RT_IMPL
#define zs_array_len(a) zi_array_len(a)
#define zv_get_raw(a, i) zi_get_raw(a, i)
#define zv_key_at(a, i) zi_key_at(a, i)
#define zv_index(a, k) zi_index(a, k)
#define zv_int(x) zi_mk_i(x)
#define zv_float(x) zi_mk_f(x)
#define zv_null() zi_mk_null()
#define zv_bool(b) zi_mk_bool(b)
#endif

V zl_cur_exc(void);
void zl_foreach_die(V it) __attribute__((noreturn));
V zl_undef_var(const char *name);

#endif
