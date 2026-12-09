# Runtime Z# napisany w Z# — plan do 0.5

**Cel wydania 0.5: 100% runtime'u jest napisane w samym Z#.** Dziś runtime natywny to ok. 1,7 tys. gęstych linii C
(`runtime/native/zs_rt.c`, `zs_native.h`, `zs_unicode.inc`) plus cienka warstwa LLVM (`runtime/llvm/zsllvm.c`). Przepisujemy go
stopniowo, funkcja po funkcji, bez przerywania działania kompilatorów.

## Inwentarz i postęp

`runtime/PORT.toml` (w archiwum źródłowym plik może nazywać się `runtime/PORT.md` — ta sama treść TOML; skrypt rozpoznaje oba) zawiera listę funkcji runtime'u (`m_<Moduł>_<metoda>` i `b_<wbudowana>`) ze statusem:

| Status | Znaczenie |
|---|---|
| `c` | tylko w C |
| `both` | wersja w Z# i w C; parytet sprawdzają testy |
| `z` | przepisane na Z#, C usunięte |

```
zsi scripts/runtime_status.zsharp            # tabela postępu per obszar + stosunek linii Z# / C
zsi scripts/runtime_status.zsharp --check    # CI: inwentarz zgodny z zs_rt.c
zsi scripts/runtime_status.zsharp --write    # odtwórz inwentarz (statusy zachowane)
```

Stan: 177 funkcji w inwentarzu (157 dotychczasowych + 20 prymitywów modułu `Raw`; skan definicji `V m_*(...) {` / `V b_*(...) {`),
**71 w stanie `both`** (106 nadal tylko w C: 20 to prymitywy `Raw`, reszta to `Socket` 16, `System` 19, `Task` 8, `Channel` 7, wbudowane 31, `File` 2, `Process` 2, `Math.pow`): 
- faza 1 (wbudowane, `runtime/z/builtins.zsharp`, `ucd.zsharp`, `num.zsharp` + `prelude.portedSource()`): `in_array`, `keys`, `values`, `range`, `reverse`, `to_hex`, `is_digit`, `is_alpha`,
  `is_alnum`, `is_space`, `is_hex_digit`, `repeat`, `array_slice`, `pad_left`, `pad_right`, `contains`, `starts_with`, `ends_with`, **`has_key`, `trim`, `index_of`, `replace`, `split`, `chars`,
  `upper`, `lower`, `strval` (float: najkrótszy zapis round-trip w Z#), `floatval` (strtod z poprawnym zaokrągleniem w Z#), `join`, `sort`, `push`, `ord`, `chr`** (+ warianty `*3` w C);
- fazy 2 (moduły, `runtime/z/sys.zsharp` na `Raw.syscall`, Linux): **`System.pid/cwd/chdir/nowNanos/time/hostname`, `File.read/write/append/exists/delete/rename/chmod/symlink/readlink/realpath/stat`,
  `Directory.exists/create/remove/list`**;
- faza 3 (`runtime/z/ucd.zsharp` + `ucd_data.zsharp`, `num.zsharp`): **`Ucd.upper/lower/fold/normalize/combining/category/version`** (tablice jako dane, ładowane leniwie do pamięci surowej; `scripts/gen-ucd-z.zsharp`
  odtwarza `ucd_data.zsharp` z `zs_unicode.inc`) oraz **`Math.floor/ceil/round/abs/min/max/sqrt`** (sqrt poprawnie zaokrąglony: Newton + reszta Dekkera, bez libm).
Nic jeszcze nie jest `z` (C nie został usunięty). Obszar `raw` (20 funkcji, status `c`) to prymitywy, które docelowo staną się intrinsikami kompilatora, a nie kodem do przepisania.
`runtime_status` raportuje dodatkowo to, czego inwentarz nie obejmuje: ok. 74 funkcji wewnętrznego API (`zv_*`, `zs_*`, `zm_*`, `zl_*`, `s_*`: wartości, operatory, ZAMM, wyjątki, echo, `zs_init`) oraz `zs_unicode.inc` — to też trzeba przepisać, zanim „100%” będzie prawdziwe.

## Jak działa przełącznik `ZS_RT`

Wersje Z# są w `lib/prelude.zsharp` (`portedSource()`) oraz w plikach `runtime/z/*.zsharp` (`errno`, `builtins`, `sys`; wkompilowane w `lib/embedded.zsharp` przez `scripts/gen-embedded-rt.zsharp`;
zmienna `ZS_RT_Z=KATALOG` wczytuje je z dysku zamiast tego — wygodne przy pracy nad runtime'em). Linker (`prelude_pass` w `lib/link.zsharp`) dokleja je do programu jako zwykłe funkcje,
a emitery (C i LLVM) dają funkcjom użytkownika pierwszeństwo przed wbudowanymi — więc wersja Z# przesłania wersję C bez zmian w emiterach.

| `ZS_RT` | Zachowanie |
|---|---|
| nieustawione / `c` | domyślnie: wbudowane z `runtime/native/zs_rt.c` |
| `z` | funkcje z `prelude.ported()` pochodzą z Z#, a wywołania modułów z `prelude.portedModules()` (`System.pid`, `File.read`, `Directory.list`…) są podmieniane przez `module_pass` (`lib/link.zsharp`) na `zsm_<Moduł>_<nazwa>` z `runtime/z/sys.zsharp` (zależności `zs_*` doklejane automatycznie; prefiks `zs_` jest zarezerwowany) |

`tests/rt_parity.zsharp` (wbudowane) i `tests/rt_sys_parity.zsharp` (System/File/Directory) muszą dać ten sam wynik (`.out`) w obu trybach; CI (`check.yml`, zadanie `rt-parity`) uruchamia go w
`zsc` i `zzc`. Dopiero zielony parytet pozwala przełączyć domyślny tryb funkcji na Z# i usunąć C (`both` → `z`).
Znane różnice w warstwie liczb i Unicode: `floatval("0x10")` (zapis szesnastkowy) daje 0.0, nie 16.0; `Math.floor/ceil/round` poza int64 i dla NaN dają INT64_MIN (jak x86-64; na aarch64 C nasyca);
`echo`/konkatenacja floatów nadal używają `fmt_float` z C (to wnętrze `text_into`) — tylko jawne `strval(...)` idzie przez Z#. Znane różnice w warstwie modułów: wymaga Linuksa (inne systemy nie mają stabilnego ABI syscalli — tam „100% w Z#” będzie oznaczać cienki `extern` do systemu);
`File.realpath` korzysta z `/proc/self/fd`; numery wywołań aarch64 są nieprzetestowane (zweryfikowano x86-64); `System.sleep/monotonic/args/env/environ`, `Process.*`, `File.readBytes/writeBytes`, `Math.pow`, `intval`, `dump`
zostają w C (sleep współgra ze schedulerem zadań, reszta potrzebuje danych startowych procesu lub `fork/exec`). Znane różnice: komunikaty błędów typów (Z# zgłasza `Exception` z nazwą funkcji), brak ochrony przed przepełnieniem w `range` przy granicy
INT64_MAX, nieznacznie niższa wydajność (wywołanie funkcji Z# zamiast C; analiza ZAMM traktuje je jak funkcje użytkownika).

| Obszar | Funkcji | Faza |
|---|---|---|
| builtins (`b_*`) | 67 | 1 |
| System, File, Directory, Process | 25 + 13 + 4 + 2 | 2 |
| Socket, Task, Channel, Math, Ucd | 16 + 8 + 7 + 8 + 7 | 3 |

## Etapy

| Wydanie | Zakres | Warunek zaliczenia |
|---|---|---|
| **0.2** | inwentarz, `runtime_status`, ten plan; `Std.Sh` jako wzorzec „biblioteka zamiast polecenia” | `--check` zielony w CI |
| **0.3** | faza 1: czyste funkcje wbudowane jako kod Z# doklejany przez linker (`lib/prelude.zsharp`, `ZS_RT=z`). Zrobione: 18 funkcji (`both`). Zostało: `has_key`, `count`, `join`, `trim`, `split`/`chars`, `replace`, `upper`/`lower`, `sort`, `push`, konwersje, `Math.*`, `Ucd.*` — część wymaga nowych prymitywów (np. test istnienia klucza) | każda funkcja: test parytetu C vs Z# (`both`), potem domyślnie Z# i usunięcie C (`z`) |
| **0.4** | faza 2: `System`, `File`, `Directory`, `Process` — Z# na cienkim zbiorze **syscalli** (open/read/write/stat/fork/exec/…) deklarowanych przez `extern` | binarka bez `zs_rt.c` dla programów nieużywających sieci |
| **0.5** | faza 3: gniazda, zadania/kanały, ZAMM w natywnym runtime; zostaje wyłącznie start (`_start`, wywołania systemowe) | `runtime_status`: 100% `z`; `runtime/native/` zawiera tylko stub startowy |

## Zasady przepisywania

1. **Parytet przed usunięciem.** Funkcja przechodzi `c` → `both` → `z`; w stanie `both` testy porównują wyniki obu wersji na tych
   samych danych (w tym przypadki brzegowe UTF-8). C usuwamy dopiero po zielonym CI na wszystkich backendach (`zsc`, `zzc`, `zst`, `zsi`).
2. **Bez regresji wydajności bez decyzji.** Przepisane funkcje mierzymy (`tests/bench`); regresja >20% wymaga uzasadnienia w CHANGELOG.
3. **Semantyka = kontrakt `runtime/main.zsharp`** (ZValue = [tag, bits], ZAMM, kody `ZS_E_*`). Referencja w Z# już istnieje; natywna
   wersja ma ją odtwarzać 1:1.
4. **Kolejność od liści**: najpierw funkcje bez efektów ubocznych, potem I/O, na końcu współbieżność.
5. **Samohosting**: po fazie 2 `zsc` kompiluje własny runtime tym samym potokiem co programy użytkownika; dlatego `embedded.zsharp`
   (`scripts/gen-embedded-rt.zsharp`) będzie zawierać źródła Z# zamiast C.

## Czego wymaga faza 2 od języka

Zrobione (ta partia):

- **moduł `Raw`** ([SPEC](SPEC.md)): surowa pamięć (`alloc/free/load*/store*/copy/fill/putStr/getStr`, bity `double`) i `Raw.syscall` jako instrukcja systemowa bez libc (x86-64, aarch64);
  zarejestrowany w `IrTables.MODULES` (emitery C i LLVM deklarują go automatycznie), z delegacją w interpreterze drzewa; test `tests/raw/raw_basic.zsharp`,
- **warstwa Z# na `Raw.syscall`** (`runtime/z/sys.zsharp`) z tablicą komunikatów `errno` (`runtime/z/errno.zsharp`) i podmianą wywołań modułów przy `ZS_RT=z`,
- **dane jako napisy**: napisy Z# są bajtowo dokładne i leżą w `.rodata`; `Raw.putStr` kopiuje je do pamięci surowej — to droga dla tablic Unicode (zamiast ~8 tys. linii C).

Zrobione dodatkowo w tej partii: **dane statyczne** (tablice Unicode jako napisy-dane + lazy load), **zamienniki libc** dla liczb (`strval`/`floatval`/`Math` bez libm/snprintf/strtod),
**operacje na wartościach bez dostępu do wnętrza** (`join`, `sort`, `push`, `ord`, `chr` na samych operatorach języka).

Do zrobienia (kolejność wg zależności; nic z tej listy nie jest jeszcze zaimplementowane — to zmiany w emiterach/kompilatorze, których nie dało się tu zweryfikować bez ziarna `zsc`):

1. **Tryb „bare”** (funkcje runtime'u bez ramek ZAMM, bez wartości dynamicznych i wyjątków) oraz typy o stałej szerokości (u8/i32/u64) — dziś `Raw.*` zwraca zwykłe liczby `V`.
   Docelowo `Raw.load/store` jako intrinsiki emitowane inline (C: `*(T*)p`, LLVM: `load/store`) zamiast wywołań funkcji `m_Raw_*`.
2. **Intrinsiki sterowania**: zapis/odtwarzanie rejestrów (wyjątki zamiast `setjmp/longjmp`) i przełączanie stosów (zadania zamiast `ucontext`) — inline asm albo `@naked`.
3. **`extern`**: wskaźniki, `int32`/`size_t`, callbacki, parametry wyjściowe, zmienne globalne i napisy binarne (dziś tylko `int64`, `double`, `const char*`); rozstrzygnąć rozbieżność
   między tym dokumentem a `STATUS.md` co do stanu `extern` w backendzie LLVM. Z `Raw.syscall` większość `extern` do libc staje się zbędna.
4. **Zamienniki libc w Z#** — zostało: `Math.pow` (semantyka `zv_pow`), `intval` ze stringa, resolver DNS (zamiast `getaddrinfo`: `/etc/hosts` + UDP na `Raw.syscall`),
   a dla `Socket.tlsConnect` decyzja: własny TLS 1.3 + X.509 (hash, AES-GCM/ChaCha20, X25519, ECDSA/RSA, łańcuch zaufania — rząd tysięcy linii) albo świadomy wyjątek (dziś `libssl` przez `dlopen`).
5. **Wnętrze wartości**: dostęp do napisów/tablic/obiektów (bufory z pojemnością, kopiowanie przy zapisie, promocja ZAMM) — warunek przepisania `dump`, `count`/`strlen`/`typeof`, operatorów `zv_*`, `b_zs_obj_*`, `b_zs_mkfn`
   oraz wydajnych wersji `push`/`join` (dziś O(n²) przy dużych danych).
6. **Dane statyczne** — zostało: kompilatorowe stałe w `.rodata` bez narzutu dekodowania hex przy pierwszym użyciu (dziś `Ucd` dekoduje ~190 KB hex leniwie).
7. **Samohosting runtime'u**: `embedded.zsharp` z kompletnym runtime'em w Z# (źródła C tylko jako ziarno), kompilacja runtime'u przez `zsc` i optymalizacja całego programu (LTO/inlining).
8. **Decyzje poza zakresem „runtime”**: `runtime/llvm/zsllvm.c` zniknie, jeśli `extern` pozwoli wołać LLVM-C bezpośrednio; linkowanie nadal robi `cc`/`clang` (alternatywa: własny zapis ELF);
   runtime'y `zst` (`.js`, `.php`, `.rs`, `.hpp`) zostają w językach docelowych, dopóki `zst` nie zacznie ich generować z Z#; ziarna bootstrapu i stage0 Rust są poza zakresem.
9. `@when(os = "...")` ([FEATURES.md](FEATURES.md)) — warianty platformowe (numery syscalli, offsety `stat`) bez preprocesora; dziś oznaczone jako niezweryfikowane.

Zob. także [BOOTSTRAP.md](BOOTSTRAP.md) i [MEMORY.md](MEMORY.md).
