#include <llvm-c/Core.h>
#include <llvm-c/Error.h>
#include <llvm-c/IRReader.h>
#include <llvm-c/Analysis.h>
#include <llvm-c/BitWriter.h>
#include <llvm-c/Target.h>
#include <llvm-c/TargetMachine.h>
#include <llvm-c/Transforms/PassBuilder.h>
#include <llvm-c/Orc.h>
#include <llvm-c/LLJIT.h>
#include <llvm/Config/llvm-config.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if LLVM_VERSION_MAJOR < 21 && !defined(ZSLLVM_ALLOW_OLD)
#error "libzsllvm wymaga nagłówków LLVM >= 21 (do testów starszych: -DZSLLVM_ALLOW_OLD)"
#endif

static char g_err[4096];
static int g_init;

static void set_err(const char *what, const char *m) { snprintf(g_err, sizeof g_err, "%s%s%s", what, m && *m ? ": " : "", m ? m : ""); }
static void set_err_e(const char *what, LLVMErrorRef e) { char *m = LLVMGetErrorMessage(e); set_err(what, m); LLVMDisposeErrorMessage(m); }

const char *zsllvm_version(void) { return LLVM_VERSION_STRING; }
const char *zsllvm_error(void) { return g_err; }
const char *zsllvm_triple(void) {
    static char buf[256];
    char *t = LLVMGetDefaultTargetTriple();
    snprintf(buf, sizeof buf, "%s", t);
    LLVMDisposeMessage(t);
    return buf;
}

static void init_all(void) {
    if (g_init) return;
    g_init = 1;
    LLVMInitializeAllTargetInfos(); LLVMInitializeAllTargets(); LLVMInitializeAllTargetMCs();
    LLVMInitializeAllAsmPrinters(); LLVMInitializeAllAsmParsers();
}

static LLVMModuleRef parse_ll(LLVMContextRef ctx, const char *ll) {
    LLVMMemoryBufferRef mb = LLVMCreateMemoryBufferWithMemoryRangeCopy(ll, strlen(ll), "prog.ll");
    LLVMModuleRef m = NULL; char *err = NULL;
    if (LLVMParseIRInContext(ctx, mb, &m, &err)) { set_err("parsowanie LLVM IR", err); LLVMDisposeMessage(err); return NULL; }
    char *verr = NULL;
    if (LLVMVerifyModule(m, LLVMReturnStatusAction, &verr)) { set_err("weryfikacja modułu", verr); LLVMDisposeMessage(verr); LLVMDisposeModule(m); return NULL; }
    LLVMDisposeMessage(verr);
    return m;
}

static const char *pipeline(int64_t level) {
    switch (level) { case 0: return "default<O0>"; case 1: return "default<O1>"; case 3: return "default<O3>"; case 4: return "default<Os>"; case 5: return "default<Oz>"; default: return "default<O2>"; }
}

const char *zsllvm_emit(const char *ll, const char *triple, int64_t level, int64_t kind, const char *out) {
    init_all();
    g_err[0] = 0;
    LLVMContextRef ctx = LLVMContextCreate();
    LLVMModuleRef m = parse_ll(ctx, ll);
    if (!m) { LLVMContextDispose(ctx); return g_err; }
    const char *res = NULL;
    char *err = NULL;
    char *host = NULL;
    if (!triple || !*triple) { host = LLVMGetDefaultTargetTriple(); triple = host; }
    LLVMTargetRef tgt;
    if (LLVMGetTargetFromTriple(triple, &tgt, &err)) { set_err("cel LLVM", err); LLVMDisposeMessage(err); res = g_err; goto done; }
    LLVMCodeGenOptLevel ol = level == 0 ? LLVMCodeGenLevelNone : level == 1 ? LLVMCodeGenLevelLess : level == 3 ? LLVMCodeGenLevelAggressive : LLVMCodeGenLevelDefault;
    LLVMTargetMachineRef tm = LLVMCreateTargetMachine(tgt, triple, "generic", "", ol, LLVMRelocPIC, LLVMCodeModelDefault);
    if (!tm) { set_err("LLVMCreateTargetMachine", "nie udało się utworzyć maszyny docelowej"); res = g_err; goto done; }
    LLVMTargetDataRef td = LLVMCreateTargetDataLayout(tm);
    LLVMSetModuleDataLayout(m, td);
    LLVMSetTarget(m, triple);
    LLVMPassBuilderOptionsRef po = LLVMCreatePassBuilderOptions();
    LLVMErrorRef e = LLVMRunPasses(m, pipeline(level), tm, po);
    LLVMDisposePassBuilderOptions(po);
    if (e) { set_err_e("optymalizacja", e); res = g_err; LLVMDisposeTargetMachine(tm); goto done; }
    if (kind == 2) {
        if (LLVMWriteBitcodeToFile(m, out)) { set_err("zapis bitkodu", out); res = g_err; }
    } else {
        if (LLVMTargetMachineEmitToFile(tm, m, (char *)out, kind == 1 ? LLVMAssemblyFile : LLVMObjectFile, &err)) { set_err("generowanie kodu", err); LLVMDisposeMessage(err); res = g_err; }
    }
    LLVMDisposeTargetMachine(tm);
done:
    if (host) LLVMDisposeMessage(host);
    LLVMDisposeModule(m);
    LLVMContextDispose(ctx);
    return res;
}

/* ── ORC LLJIT: program wykonywany w procesie (bez pliku wykonywalnego i bez linkera) ── */
int64_t zsllvm_jit(const char *ll, const char *rtobj, const char *args) {
    init_all();
    LLVMInitializeNativeTarget(); LLVMInitializeNativeAsmPrinter();
    g_err[0] = 0;
    /* LLVMOrcThreadSafeContextGetContext nie istnieje w LLVM-C >= 21 (niejawna deklaracja ucinała wskaźnik do int) —
     * kontekst tworzymy sami i przekazujemy ThreadSafeContext na własność */
    LLVMContextRef ctx = LLVMContextCreate();
    LLVMOrcThreadSafeContextRef tsc = LLVMOrcCreateNewThreadSafeContextFromLLVMContext(ctx);
    LLVMModuleRef m = parse_ll(ctx, ll);
    if (!m) { LLVMOrcDisposeThreadSafeContext(tsc); return -1; }
    LLVMOrcLLJITRef jit = NULL; LLVMErrorRef e;
    if ((e = LLVMOrcCreateLLJIT(&jit, NULL))) { set_err_e("ORC: tworzenie LLJIT", e); return -2; }
    LLVMOrcJITDylibRef dl = LLVMOrcLLJITGetMainJITDylib(jit);
    LLVMOrcDefinitionGeneratorRef gen = NULL;
    if ((e = LLVMOrcCreateDynamicLibrarySearchGeneratorForProcess(&gen, LLVMOrcLLJITGetGlobalPrefix(jit), NULL, NULL))) { set_err_e("ORC: symbole procesu", e); return -3; }
    LLVMOrcJITDylibAddGenerator(dl, gen);
    if (rtobj && *rtobj) {
        LLVMMemoryBufferRef ob; char *merr = NULL;
        if (LLVMCreateMemoryBufferWithContentsOfFile(rtobj, &ob, &merr)) { set_err("odczyt obiektu runtime", merr); LLVMDisposeMessage(merr); return -4; }
        if ((e = LLVMOrcLLJITAddObjectFile(jit, dl, ob))) { set_err_e("ORC: dodanie obiektu runtime", e); return -5; }
    }
    LLVMOrcThreadSafeModuleRef tsm = LLVMOrcCreateNewThreadSafeModule(m, tsc);
    LLVMOrcDisposeThreadSafeContext(tsc);
    if ((e = LLVMOrcLLJITAddLLVMIRModule(jit, dl, tsm))) { set_err_e("ORC: dodanie modułu", e); return -6; }
    LLVMOrcExecutorAddress addr = 0;
    if ((e = LLVMOrcLLJITLookup(jit, &addr, "main"))) { set_err_e("ORC: brak symbolu main", e); return -7; }
    /* argv: [program, args...] */
    int argc = 1; const char *p = args ? args : "";
    if (*p) { argc++; for (const char *q = p; *q; q++) if (*q == 0x1f) argc++; }
    char **argv = calloc((size_t)argc + 1, sizeof *argv);
    argv[0] = strdup("zsi-jit");
    if (*p) {
        char *copy = strdup(p), *s = copy; int i = 1;
        for (;;) { char *t = strchr(s, 0x1f); if (t) *t = 0; argv[i++] = s; if (!t) break; s = t + 1; }
    }
    int (*entry)(int, char **) = (int (*)(int, char **))(uintptr_t)addr;
    fflush(NULL);
    int rc = entry(argc, argv);
    fflush(NULL);
    return rc;
}
