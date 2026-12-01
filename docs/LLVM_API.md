# LLVM-C API w zsc i zsi (LLVM 21, system `extern`)

`zsc` nie musi już uruchamiać procesów `opt` / `llc`: woła LLVM bezpośrednio przez **LLVM-C API** (nagłówki `llvm-c` z LLVM 21),
a robi to systemem `extern` języka Z#.

## Architektura

```
zsc (Z#)  --extern "c"-->  zs_llvm_*  (runtime/native/zs_rt.c, dlopen)  -->  libzsllvm.so  -->  libLLVM 21
                                                                    (runtime/llvm/zsllvm.c, nagłówki llvm-c)
```

- `runtime/llvm/zsllvm.c` — most kompilowany z nagłówkami `llvm-c` (Core, IRReader, Analysis, BitWriter, Target, TargetMachine,
  Transforms/PassBuilder, Orc, LLJIT). Prosta sygnatura C (`int64_t` / `const char *`), więc Z# woła go bez dodatkowych typów.
  - `zsllvm_emit(ll, triple, level, kind, out)` — `LLVMParseIRInContext` → `LLVMVerifyModule` → `LLVMRunPasses("default<On>")` →
    `LLVMTargetMachineEmitToFile` (obiekt / asembler) lub `LLVMWriteBitcodeToFile`.
  - `zsllvm_jit(ll, rtobj, args)` — ORC LLJIT: moduł IR + obiekt runtime (`zs_rt.o`) dodawane do JIT-a, symbole libc z procesu,
    wykonanie `main` w procesie.
- `runtime/native/zs_rt.c` — cienkie forwardery `zs_llvm_open/version/triple/emit/jit/error` ładujące most przez `dlopen`.
  Dzięki temu brak LLVM 21 nigdy nie psuje `zsc`/`zsi` — działa wtedy dotychczasowa ścieżka narzędziowa.
- `zsc-main/src/llvmapi.zsharp` — deklaracje `extern "c" { ... }` i logika wyboru backendu.

## Budowanie mostu

```
scripts/build-zsllvm.sh            # wymaga llvm-config z LLVM >= 21 (np. pakiet llvm-21-dev); wynik: runtime/llvm/build/libzsllvm.so
LLVM_CONFIG=/usr/lib/llvm-21/bin/llvm-config scripts/build-zsllvm.sh
```

Biblioteka jest szukana w: `--llvm-shim`, `$ZS_LLVM_SHIM`, `$ZS_HOME/runtime/llvm/build/libzsllvm.so`, `$ZS_HOME/lib/`, ścieżce systemowej.

## Użycie

| polecenie | działanie |
|---|---|
| `zsc build x.zsharp` | LLVM-C API (jeśli most jest dostępny), inaczej opt/llc/clang |
| `zsc build x.zsharp --emit obj\|asm\|bc` | bez zewnętrznych narzędzi LLVM |
| `zsc jit x.zsharp [args]` | ORC JIT w procesie, bez pliku wykonywalnego i linkera |
| `zsc toolchain` | pokazuje, który backend jest aktywny |
| `zsi --orc x.zsharp` (`--jit`, `ZSI_ORC=1`) | to samo przez zsi; bez API — kompilacja z cache |

Tryby: `--llvm-api` / `ZS_LLVM_API=1` (wymuś, błąd gdy brak), `--no-llvm-api` / `ZS_LLVM_API=0` (tylko narzędzia), domyślnie auto.
Linkowanie nadal wykonuje sterownik C (`cc`/`clang`) — LLVM-C nie ma API linkera. `ZS_ALLOW_OLD_LLVM=1` obniża próg wersji do 17.

## Status weryfikacji
Zweryfikowane na nagłówkach i bibliotekach **LLVM 18.1.3** (`ZSLLVM_ALLOW_OLD`); użyte funkcje LLVM-C są stabilne w 18–21, ale
test na LLVM 21 trzeba wykonać u siebie: `ZSLLVM_ALLOW_OLD` nie jest wtedy potrzebne.
