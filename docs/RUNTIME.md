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
**112 w stanie `both` (63,3%)**. 65 nadal tylko w C: 20 prymitywów `Raw`, `Task` 8 i `Channel` 7 (przełączanie stosów), 27 wbudowanych wymagających wnętrza wartości
(obiekty i domknięcia `zs_obj_*`/`zs_mkfn`/`zs_fn_*`, `zs_sget/sset`, `throw_v`, `getmessage`, `count`, `strlen`, `typeof`, `is_*`, `substr`), `System.gc/gcStats` (ZAMM), `Socket.tlsConnect` (libssl).

| Sesja | Zakres | `both` / inwentarz | Postęp |
|---|---|---|---|
| plan | inwentarz, `runtime_status`, ten dokument | 0 / 157 | 0% |
| faza 1 (start) | 18 czystych wbudowanych w `prelude.portedSource()` | 21 / 157 | 13,4% |
| fazy 1–2 | moduł `Raw`, `runtime/z/{errno,builtins,sys}`: System/File/Directory na syscallach | 48 / 177 | 27,1% |
| faza 3 | `Ucd`, `Math`, `strval/floatval`, `upper/lower`, `join/sort/push/ord/chr` | 71 / 177 | 40,1% |
| faza 2, część 2 | `Process`, `System.*` (środowisko, argumenty, bajty, zegar, stdin…), `File.readBytes/writeBytes`, `intval`, `boolval` | 91 / 177 | 51,4% |
| faza 2, część 3 | `Socket` (15 z 16, własny resolver DNS), `System.localOffset` (TZif + POSIX TZ), `read_line` | 108 / 177 | 61,0% |
| **faza 2, część 4 (ta)** | `Math.pow` (double-double), `dump`, `System.sleep`, `System.resolveImport` | **112 / 177** | **63,3%** |

Miary uzupełniające (ta sesja): bez prymitywów `Raw` (docelowo intrinsiki kompilatora, nie kod do przepisania) — 112 / 157 = 71,3%; razem z 74 funkcjami wewnętrznego API
(`zv_*`, `zs_*`, `zm_*`, `zl_*`, `s_*`), które inwentarz nie obejmuje, a które też trzeba przepisać — 112 / 251 = 44,6% (przed sesją 108 / 251 = 43,0%).
Linie: runtime w Z# ok. 3,6 tys. (z `ucd_data` i referencyjnym `main.zsharp`), runtime w C 1737 + 144 (+ 7999 linii danych `zs_unicode.inc`).
**Dalszy postęp wymaga zmian w kompilatorze** (intrinsiki `Raw.*`, odczyt tagu i długości wartości, przełączanie stosów, układ wartości opisany w Z#); wszystko, co da się wyrazić przez syscalle i arytmetykę, jest już w Z#.
- faza 1 (wbudowane, `runtime/z/builtins.zsharp`, `ucd.zsharp`, `num.zsharp` + `prelude.portedSource()`): `in_array`, `keys`, `values`, `range`, `reverse`, `to_hex`, `is_digit`, `is_alpha`,
  `is_alnum`, `is_space`, `is_hex_digit`, `repeat`, `array_slice`, `pad_left`, `pad_right`, `contains`, `starts_with`, `ends_with`, **`has_key`, `trim`, `index_of`, `replace`, `split`, `chars`,
  `upper`, `lower`, `strval` (float: najkrótszy zapis round-trip w Z#), `floatval` (strtod z poprawnym zaokrągleniem w Z#), `join`, `sort`, `push`, `ord`, `chr`** (+ warianty `*3` w C);
- fazy 2 (moduły, `runtime/z/sys.zsharp` na `Raw.syscall`, Linux): **`System.pid/cwd/chdir/nowNanos/time/hostname`, `File.read/write/append/exists/delete/rename/chmod/symlink/readlink/realpath/stat`,
  `Directory.exists/create/remove/list`**;
- faza 2, część 2 (`runtime/z/sys.zsharp`, `proc.zsharp`, `num.zsharp`): **`System.os/architecture/version/dirname/cpuCount/monotonic/stdinRead/bytes/fromBytes/args/env/environ/setEnv/unsetEnv`,
  `File.readBytes/writeBytes`, `Process.exec/run`, `intval`, `boolval`**. Stan procesu (środowisko, argumenty, początek zegara monotonicznego, architektura) trzymany jest w `zs_sget/zs_sset`;
  środowisko i argumenty pochodzą z `/proc/self/environ` i `/proc/self/cmdline` (z obsługą `ZS_ARG0` jak w `zs_init`), `setEnv/unsetEnv` działają na liście wpisów jak `setenv/unsetenv` z glibc.
  `Process` = `clone(SIGCHLD)` + `execve` z wyszukiwaniem w `PATH` jak `execvp` (EACCES/ENOENT/ENOEXEC) + `wait4` + `pipe2`/`ppoll`. Wewnętrzne wywołania `System.bytes` w kodzie runtime'u Z#
  zastąpiono `zsm_System_bytes` (kod runtime'u nie zależy już od C-owego `System.bytes`).
- faza 2, część 3 (`runtime/z/net.zsharp`, `tz.zsharp`, `sys.zsharp`): **`Socket.resolve/tcpConnect/tcpListen/accept/read/write/close/setTimeout/udpBind/sendTo/recvFrom/localAddr/peerAddr/readBytes/writeBytes`,
  `System.localOffset`, `read_line`**. Uchwyty Z# to liczby >= 1048576; uchwyty C (< 1048576, np. z `Socket.tlsConnect`) trafiają do C-owych funkcji modułu, więc TLS działa jak dotąd. Gdy żyją zadania (`Task`),
  oczekiwanie na gotowość deskryptora oddaje sterowanie (`System.sleep(1)` + `ppoll` bez czekania), bez zadań funkcje blokują jak w C. Własny resolver: zapis liczbowy (IPv4 jak `inet_aton`, IPv6 jak `inet_pton`,
  tekst jak `inet_ntop`), potem `/etc/hosts` (`ZS_HOSTS`), potem DNS po UDP wg `/etc/resolv.conf` (`ZS_RESOLV_CONF`), zapytania A i AAAA, kolejność wg reguły 6 RFC 6724 (IPv6 przed IPv4).
  `localOffset`: plik TZif v2+ (przejścia 64-bitowe + reguła z końcówki pliku) i zapis POSIX TZ jak `tzset` z glibc, razem z jej cechą dla lat <= 1970. `read_line` i `System.stdinRead` dzielą bufor stdin (w trybie `z`).
- faza 2, część 4 (`runtime/z/pow.zsharp`, `resolve.zsharp`, `builtins.zsharp`, `sys.zsharp`): **`Math.pow`, `dump`, `System.sleep`, `System.resolveImport`**. `Math.pow`: część całkowita jak `zv_pow`
  (szybkie potęgowanie, przy przepełnieniu float), część zmiennoprzecinkowa — reguły C99 dla wartości szczególnych oraz `exp(y·ln x)` w arytmetyce double-double (ln przez szereg atanh, exp przez redukcję o ln 2,
  szereg Taylora i 8 kwadratów); wynik jest **poprawnie zaokrąglony**, także dla wyników podnormalnych. `dump` używa `echo`, więc zachowuje kolejność względem wyjścia programu. `System.sleep` usypia przez scheduler,
  gdy żyją zadania (`Task.count() > 0`), inaczej `nanosleep`.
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
| nieustawione / `z` | **domyślnie**: funkcje z `prelude.ported()`, moduły z `prelude.portedModules()`, operator `.`/`.=`, `echo` i zamiana na tekst pochodzą z Z# |
| `c` | wbudowane z `runtime/native/zs_rt.c` (tryb referencyjny do testów parytetu; `tests/rt_ops_parity`, `rt_rawz_parity` wymagają `z`) |
| `z` | funkcje z `prelude.ported()` pochodzą z Z#, a wywołania modułów z `prelude.portedModules()` (`System.pid`, `File.read`, `Directory.list`…) są podmieniane przez `module_pass` (`lib/link.zsharp`) na `zsm_<Moduł>_<nazwa>` z `runtime/z/sys.zsharp` (zależności `zs_*` doklejane automatycznie; prefiks `zs_` jest zarezerwowany) |

`tests/rt_parity.zsharp` (wbudowane) i `tests/rt_sys_parity.zsharp` (System/File/Directory) muszą dać ten sam wynik (`.out`) w obu trybach; CI (`check.yml`, zadanie `rt-parity`) uruchamia go w
`zsc` i `zzc`. Dopiero zielony parytet pozwala przełączyć domyślny tryb funkcji na Z# i usunąć C (`both` → `z`).
Znane różnice w warstwie liczb i Unicode: `floatval("0x10")` (zapis szesnastkowy) daje 0.0, nie 16.0; `Math.floor/ceil/round` poza int64 i dla NaN dają INT64_MIN (jak x86-64; na aarch64 C nasyca);
`echo`/konkatenacja floatów nadal używają `fmt_float` z C (to wnętrze `text_into`) — tylko jawne `strval(...)` idzie przez Z#. Znane różnice w warstwie modułów: wymaga Linuksa (inne systemy nie mają stabilnego ABI syscalli — tam „100% w Z#” będzie oznaczać cienki `extern` do systemu);
`File.realpath` korzysta z `/proc/self/fd`; numery wywołań aarch64 są nieprzetestowane (zweryfikowano x86-64); `System.gc/gcStats`, `Socket.tlsConnect` i wymienione wyżej 27 wbudowanych, `Task`, `Channel`, `Raw` zostają w C (`gc*` należy do ZAMM, `tlsConnect` korzysta z libssl, reszta wymaga intrinsików kompilatora).
Nowe różnice (część 4): `Math.pow` jest poprawnie zaokrąglony, a glibc myli się w ostatnim bicie w ok. 0,1% losowych wejść i zależy od wariantu CPU (z FMA lub bez), więc wynik Z# może różnić się od C o 1 ULP w tych przypadkach;
`resolveImport` czyta `Z#.toml` linia po linii bez limitu 2048 znaków i bez normalizacji ścieżek (jak w C); `System.sleep` w trybie zadań opróżnia stdout przez `close(-1)`.
Nowe różnice (część 3): `Socket` — kolejność adresów to tylko reguła 6 RFC 6724 (bez testu osiągalności i wyboru adresu źródłowego), brak domen wyszukiwania i opcji `resolv.conf` poza `nameserver`, oczekiwanie w zadaniach odpytuje co 1 ms zamiast czekać na zdarzenie,
`localOffset` pomija sekundy przestępne (strefy `right/`) i dla zapisu POSIX z DST bez reguł używa reguł USA także przed 2007; `read_line` w trybie `z` czyta stdin własnym buforem 64 KB (nie stdio).
Nowe różnice (część 2): środowisko i argumenty czytane z `/proc` (bez `/proc` są puste), `System.cpuCount` z `/sys/devices/system/cpu/online` (glibc ≥ 2.34 bywa liczył z `sched_getaffinity`), architektura rozpoznawana sondą `getpid` (tylko x86-64 i aarch64),
`intval("0x...")` obsługuje tylko zapis szesnastkowy całkowity (bez części ułamkowej i wykładnika `p`), poza zakresem int64 jak w C na x86-64 (INT64_MIN), `Process` bez `vfork` (zwykłe `clone`) i z `ppoll` zamiast `select`,
klucze `environ()` będące liczbami (`"123"`) stają się kluczami całkowitymi (C zachowuje napisy). Znane różnice: komunikaty błędów typów (Z# zgłasza `Exception` z nazwą funkcji), brak ochrony przed przepełnieniem w `range` przy granicy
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
4. **Zamienniki libc w Z#** — zostało: nic z listy — `Math.pow`, `intval`, `localOffset` i resolver DNS są już w Z# (zamiast `getaddrinfo`: `/etc/hosts` + UDP na `Raw.syscall`),
   a dla `Socket.tlsConnect` decyzja: własny TLS 1.3 + X.509 (hash, AES-GCM/ChaCha20, X25519, ECDSA/RSA, łańcuch zaufania — rząd tysięcy linii) albo świadomy wyjątek (dziś `libssl` przez `dlopen`).
5. **Wnętrze wartości**: dostęp do napisów/tablic/obiektów (bufory z pojemnością, kopiowanie przy zapisie, promocja ZAMM) — warunek przepisania `dump`, `count`/`strlen`/`typeof`, operatorów `zv_*`, `b_zs_obj_*`, `b_zs_mkfn`
   oraz wydajnych wersji `push`/`join` (dziś O(n²) przy dużych danych).
6. **Dane statyczne** — zostało: kompilatorowe stałe w `.rodata` bez narzutu dekodowania hex przy pierwszym użyciu (dziś `Ucd` dekoduje ~190 KB hex leniwie).
7. **Samohosting runtime'u**: `embedded.zsharp` z kompletnym runtime'em w Z# (źródła C tylko jako ziarno), kompilacja runtime'u przez `zsc` i optymalizacja całego programu (LTO/inlining).
8. **Decyzje poza zakresem „runtime”**: `runtime/llvm/zsllvm.c` zniknie, jeśli `extern` pozwoli wołać LLVM-C bezpośrednio; linkowanie nadal robi `cc`/`clang` (alternatywa: własny zapis ELF);
   runtime'y `zst` (`.js`, `.php`, `.rs`, `.hpp`) zostają w językach docelowych, dopóki `zst` nie zacznie ich generować z Z#; ziarna bootstrapu i stage0 Rust są poza zakresem.
9. `@when(os = "...")` ([FEATURES.md](FEATURES.md)) — warianty platformowe (numery syscalli, offsety `stat`) bez preprocesora; dziś oznaczone jako niezweryfikowane.

Zob. także [BOOTSTRAP.md](BOOTSTRAP.md) i [MEMORY.md](MEMORY.md).

## Sesja: operatory wartości i prymitywy `Raw` w Z# (`runtime/ops.zsharp`, `runtime/rawz.zsharp`)

Wersje komponentów bez zmian. Zweryfikowane prawdziwym kompilatorem (`zzc` zbudowany ze źródeł z archiwum, ziarno: wydana binarka `zzc`; gcc 13.3), nie tylko modelem.

**Nowe intrinsiki `Raw`** (C: `m_Raw_addw/subw/mulw/shru`; tabela arności w `lib/ir.zsharp`, deklaracje w `zs_native.h`, inwentarz `PORT.md`): arytmetyka modulo 2^64 i przesunięcie logiczne.
Odblokowują to, co wcześniej było niemożliwe w Z# (`*` i `+` sprawdzają przepełnienie): haszowanie kluczy i arytmetykę z kontrolą przepełnienia.

**`runtime/ops.zsharp`** — odpowiedniki wewnętrznych funkcji C (prefiks `zs_ops_`): `zv_truthy`, `zv_ident`, `zv_eq`, `zv_cmp`, `key_eq`, `norm_key`, `hash_key` (FNV-1a 64 i miksowanie liczb, wartości zgodne z referencją w Pythonie),
`zv_add` (także suma tablic), `zv_sub`, `zv_mul`, `zv_div`, `zv_mod`, `zv_bitand/or/xor`, `zv_shl`, `zv_shr`, `zv_bitnot`, `zv_neg`, `zv_pow`. Wyniki i komunikaty błędów są porównywane z operatorami natywnymi
(`tests/rt_ops_parity.zsharp`, ~5 tys. par). Różnice świadome: `MIN / -1` i `MIN % -1` w C kończą się SIGFPE (UB), wersja Z# zwraca poprawny wynik/zgłasza przepełnienie; `zv_pow` dla wyników float używa `Math.pow` (zgodny z C do 1e-15 względnie).
Nie przepisano: `zv_concat`/`to_text`/`text_into`/`fmt_float` (formatowanie), tablic (`arr_*`), ZAMM (`zm_*`), wyjątków (`zs_raise`, `zs_reraise`), `zs_init`, `echo`.

**`runtime/rawz.zsharp`** — 9 prymitywów `Raw` wyrażonych przez pozostałe (`zs_raw_load16/load32/load32s/store16/store32/copy/fill/putStr/getStr`), status `both` w `PORT.md`;
`tests/rt_rawz_parity.zsharp` (w tym `copy` z nakładaniem się obszarów w obie strony i komunikaty błędów). Zostaje 35 prymitywów w C: `alloc free load8 load64 loadf store8 store64 storef bits fromBits tag payload val gcAlloc raise stat pin find gget gset
coNew coResume coYield coCur coResult coExc coFree dlopen dlsym call syscall addw subw mulw shru` — każdy wymaga albo instrukcji maszynowej/ABI, albo dostępu do wnętrza wartości, albo przełączania stosów.

**Dostęp z programów:** `lib/prelude.zsharp` (`internalNames()`, tylko tryb `ZS_RT=z`) udostępnia `zs_ops_*` i `zs_raw_*`; testy uruchamiać z `ZS_RT=z`. Emitery nadal wołają `zv_*` i `m_Raw_*` z C — podmiana to osobny krok
(zmiana w `emit_c`/`emit_llvm`; `zsc` nadal nieprzetestowany: brak LLVM 21).
`lib/embedded.zsharp` zregenerowany (`scripts/gen-embedded-rt.zsharp`); generator czyta `runtime/z/`, więc w archiwum, gdzie pliki leżą w `runtime/`, uruchamiano go na kopii z `runtime/z/`.

## Sesja 3: domyślnie Z#, formatowanie w Z# (`runtime/text.zsharp`)

- **Tryb domyślny to `z`** (`prelude.mode()`, `emit_c`: `ZS_RT` nieustawione = Z#; `ZS_RT=c` = natywny C). Kompilator zbudowany w trybie Z# wytwarza kod C identyczny bajt w bajt z kompilatorem zbudowanym w trybie C;
  pełna seria testów (`rt_*_parity`, `runtime_test`, `basics`, `conformance`) przechodzi w trybie domyślnym; budowa `zzc` trwa ok. 35 s zamiast ok. 22 s (kod Z# zamiast C).
- **`runtime/text.zsharp`**: `zs_ops_text` (odpowiednik `text_into`/`dump_into`/`to_text`: null, bool, int, float przez `zs_fmt_float`, napisy i zrzut napisów, tablice, obiekty, wyjątki, funkcje), `zs_ops_concat`, `zs_ops_itoa`, `zs_ops_dump_str`.
  `value_rw` (`lib/link.zsharp`) w trybie `z` podmienia operator `.`, `$zmienna .= ...` i argumenty `echo` na wywołania tych funkcji — więc `echo`/konkatenacja floatów, tablic i obiektów nie idą już przez `fmt_float`/`text_into` z C.
  W tym pliku nie wolno używać `.`, `.=` ani `echo` (rekurencja po podmianie). `Raw.gcAlloc` alokuje w arenie bieżącej ramki — adres nie może wracać z funkcji pomocniczej (błąd znaleziony i naprawiony w tej sesji).
  Test: `tests/rt_text_parity.zsharp` (identyczny wynik w `c` i `z`).
- Nadal w C (używane przez kod C: wyjątki, `join`, zapis plików, gniazda itd.): `text_into`, `fmt_float`, `dump_str`, `to_text`, `zv_concat`.

## Sesja 4: intrinsiki `Raw` w `emit_c` (`zi_*`)

20 prymitywów `Raw` (`tag payload val load8/16/32/32s/64/f store8/16/32/64/f bits fromBits addw subw mulw shru`) `emit_c` wstawia jako funkcje inline z `runtime/include/zs_native.h` (`zi_*`) zamiast wywołań `m_Raw_*` z `zs_rt.c`.
Zachowanie i komunikaty błędów są identyczne (ścieżki błędów: `zi_slow_*` w `zs_rt.c`; `tests/rt_raw_intrinsics`). `emit_llvm` nadal woła `m_Raw_*` (bez LLVM nie sprawdzone), więc funkcje w C zostają.
Pomiar prostej pętli (5 mln iteracji): bez różnicy w czasie, bo dominują operatory `zv_*` — intrinsiki są warunkiem wstępnym podmiany operatorów na `zs_ops_*`.
(Ten akapit o operatorach jest nieaktualny — zob. „Sesja 5”.)

## Sesja 5: operatory przez Z# (szybka ścieżka inline + wolna ścieżka w Z#), LLVM, narzędzia

- **Operatory w trybie `z`** (`emit_c`: `zbin/zun/zcmp/zeq`): `+ - * / % & | ^ << >> == != === !== < > <= >=`, `-`, `~`, `++`/`--` — szybka ścieżka inline (`zi_f_*` w `zs_native.h`: int, float, bool, napisy),
  a przy braku pokrycia (przepełnienie, dzielenie przez zero, tablice, typy mieszane, błędy) wywołanie `f_zs_ops_*` z `runtime/ops.zsharp` (funkcje doklejane zawsze: `prelude.opsNames()` + parametr `$force` w `prelude_pass`).
  Wnętrze `zs_ops_*` używa `zv_*` z C (inaczej rekurencja). Funkcje `zs_*` są emitowane z `L()` wyłączonym (`#define L(n) ((void)0)`), więc błędy z wolnej ścieżki niosą linię wołającego.
  Testy: `tests/rt_ops_line_parity` (4 881 wyników i komunikatów błędów identycznych w `c` i `z`), `tests/rt_ops_lines.sh` (linie nieobsłużonych wyjątków, 12 przypadków).
  `INT64_MIN / -1` i `% -1` w C = SIGFPE; w Z# poprawnie (wynik/przepełnienie). Pomiar (fib + pętle int/float + tablica): c 0,47 s, z (przed) 0,47 s, z (teraz) 0,33 s.
- **Duże napisy:** limit `Raw.gcAlloc` podniesiony z 1 MiB do 4 GiB (poprzednio konkatenacja w Z# padała na napisach > 1 MiB; wychodziło to w `zsc`). Test: `tests/rt_bigstr`.
- **`emit_llvm`**: intrinsiki `Raw` inline (`tag payload val load*/store* bits fromBits addw subw mulw shru`) i szybkie ścieżki int dla `+ - * < > <= >= === !==` (wolna ścieżka = wywołanie z C, więc komunikaty bez zmian). Zweryfikowane `zsc` z LLVM 18 (`ZS_ALLOW_OLD_LLVM=1`): wszystkie testy `rt_*`, `basics`, `runtime_test`, `conformance` (26/26). Benchmark: 0,51 → 0,38 s.
- **`zsi` i `zst` linkują w trybie `c`** (`src/main.zsharp`: `ZS_RT=c` na czas `link.link`, potem przywracane): interpreter drzewa i transpilator nie obsługują kodu runtime'u opartego na `Raw.*`. `zst`: wyniki identyczne z baseline; `zsi`: 19 ok / 1 błąd (`toml`; w oryginale 18 ok / 2 błędy).
- **`extern` o nazwie wbudowanej funkcji** (np. `strlen` z libc) zastępuje wersję z prelude (`prelude_pass` pomija nazwy z `:Extern`).
- **`lib/interp_rt.zsharp`**: `Raw.addw/subw/mulw/shru` w interpreterze.
- Luki w środowisku testowym (jak w oryginale): brak `tests/run_conformance.sh` w archiwum (kroki „konformancja” w `zst`/`zzc`/`zsc`), brak `rustc`/`php`, LLVM 18 zamiast 21 (krok „odmowa dla LLVM 18” nie ma sensu z `ZS_ALLOW_OLD_LLVM=1`).
- **Dane Unicode w C wyłączone w trybie domyślnym**: `zs_rt.c` ma `#ifndef ZS_NO_UCD` wokół `#include "zs_unicode.inc"` i funkcji zależnych od tablic (`uc_map`..`b_lower`, `m_Ucd_upper`..`m_Ucd_version`);
  `zzc` kompiluje runtime z `-DZS_NO_UCD`, gdy `ZS_RT` != `c` (obiekt runtime 293 KB → 190 KB). Tryb `ZS_RT=c` nadal ma Unicode w C (`zs_unicode.inc` zostaje w repozytorium). Testy: `rt_ucd_parity`, `rt_string_parity`, `rt_value_parity` w obu trybach.
  `zsc` kompiluje runtime bez tej flagi (Unicode w C zostaje) — nie zmieniane.
- **Nie ruszone** (wymagają zmian w emiterach/ZAMM): wyjątki (`zv_exc_new`, `zs_raise`/`zs_reraise`), podstawowe operacje tablicowe (`zv_index`, `zv_set`, `zv_append`, `arr_*`), ZAMM (`zm_*`), alokator (`Raw.alloc/free`).
- **Prawdziwość wartości (`if`, `while`, `for`, `!`, `&&`, `||`, `?:`)** w trybie `z`: makro `zi_truthy` (`zs_native.h`) — null/bool/int inline, reszta (float, napisy, tablice, obiekty) w `zs_ops_truthy` (Z#). W programach testowych ~420 wywołań `zv_truthy` z C zastąpionych; pomiar (fib + pętle + tablica): 0,33 s → 0,25 s.
  Uwaga implementacyjna: nazwa funkcji jest wstawiana w miejscach emisji (`$this->tf`), a NIE przez zamianę tekstu w gotowym C — taka zamiana zmieniała też literały napisów w kompilowanych programach (zepsuło to `emit_llvm` w `zsc`).

## Sesja 6: konstruktory, wyjątki, bateria pamięci

- **Konstruktory wartości jako makra inline** (`zs_native.h`: `zv_int/zv_float/zv_null/zv_bool` → `zi_mk_*`) w kodzie wygenerowanym; `zs_rt.c` definiuje `ZS_RT_IMPL` i zachowuje wersje zewnętrzne (używa ich backend LLVM). Pomiar: 0,25 s → 0,15 s.
- **Konstruktor wyjątku w Z#** (`zs_ops_exc_new` w `ops.zsharp`; `emit_c.excNew`): w trybie `z` `new Error/Exception` alokuje `ZExc` przez `Raw.gcAlloc(32)` (układ: `kind:int32`, `msg` = tag + słowo danych od +8, `line` od +24); linię ustawia `zs_raise`.
  W C zostaje `zv_exc_new` (używane przez `zs_die` i zadania). `setjmp`/`longjmp` (`zs_raise`, `zs_reraise`) nadal w C.
- **Bateria pamięci**: `tests/rt_stress` (duże tablice, copy-on-write, zagnieżdżenie, klucze mieszane, napisy, obiekty, domknięcia, wyjątki w pętli, rekurencja, sortowanie; wynik identyczny w `c` i `z`).
  Cała seria (`rt_*`, `basics`, `runtime_test`, `conformance`) przechodzi pod **ASan + UBSan** w trybie domyślnym:
  `zzc -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer test.zsharp -o t && ASAN_OPTIONS=detect_leaks=0 ./t`.
- **Błąd znaleziony przez UBSan i naprawiony:** `arr_put` przepełniał `int64_t` (`k.u.i + 1`) przy kluczu `INT64_MAX` (UB); teraz saturuje (`a->next`).
- **Nie przeniesione do Z#** (po ocenie): tablice (`zv_index/set/append/arr_*` — gorące ścieżki, spięte z areną), ZAMM (`zm_*`), alokator `Raw.alloc/free` (wskaźniki z `calloc` krążą też poza Z# — własny alokator nie odróżniłby cudzych wskaźników przy `free`).

## Sesja 7: weryfikacja na LLVM 21, `emit_llvm`, `zst`

- **LLVM 21.1.8** (conda-forge) + nowy `scripts/build-zsllvm.sh` (opisany w `docs/LLVM_API.md`, brakował w archiwum) → `runtime/llvm/build/libzsllvm.so`. Zbudowane i przetestowane: backend LLVM-C API, `zsc jit`, ścieżka narzędziowa. Błąd w `zsllvm.c` naprawiony:
  `LLVMOrcThreadSafeContextGetContext` nie istnieje w LLVM-C 21 (niejawna deklaracja ucinała wskaźnik) — kontekst tworzony jest teraz przez `LLVMContextCreate` + `LLVMOrcCreateNewThreadSafeContextFromLLVMContext`.
- **`emit_llvm`: analiza „pożyczania” argumentów** (jak w `emit_c`; `argRegsFor`, `borrowOf/Safe/Writes`): bez niej tryb Z# pod LLVM kopiował tablice przy każdym zapisie (test `regex`: 3,6 GB → 368 MB, jak GCC).
- **Wyniki (LLVM 21, tryb domyślny):** rdzeń 27/27, konformancja `zsc` 26 ok / 0 błędów, `zzc` 26 ok / 0 błędów, zestaw `zsc` bez FAIL.
- **`zst`: cel `c` usunięty** (natywne C robią `zzc` i `zsc`); zostają `js`, `php`, `rust`, `cpp`, `php-src`. `zst` linkuje w trybie `ZS_RT=c` (transpilator nie tłumaczy kodu runtime'u opartego na `Raw.*`). Zestaw `zst` zielony (pomijane: `php`, `rustc` — brak w środowisku).
- **Testy:** `tests/run_conformance.sh` zastąpiony przez `tests/run_conformance.zsharp` (testy `zst`/`zsc` wołają teraz `zsi tests/run_conformance.zsharp ...`); `tests/std/toml.out` odświeżony (nieaktualny już w oryginale).
- **Nie zrobione:** szybsza konkatenacja (rezerwa pojemności), inline akcesorów `foreach`, `echo`/wypisywanie wyjątku/`zs_init` w Z#, więcej szybkich ścieżek w `emit_llvm`.

## Sesja 8: wydajność trybu Z#, wypisywanie wyjątków, `Raw.find`, `emit_llvm`

- **`foreach`/indeksowanie inline** (`zs_native.h`: `struct ZArr` przeniesiony do nagłówka; `zi_array_len`, `zi_get_raw`, `zi_key_at`, `zi_index` — int-klucz w zakresie inline, reszta w `zv_index`). Makra aktywne poza `zs_rt.c` (`ZS_RT_IMPL`).
- **`Raw.divs/mods`** (nowe intrinsiki: dzielenie i reszta z obcięciem; C `m_Raw_divs/mods`, inline `zi_divs/zi_mods`, tabela arności, `interp_rt`, `PORT.md`, `SPEC.md`) → `zs_ops_itoa` w Z# bez wolnych wywołań `zv_*`.
- **Wnętrze `zs_ops_*`** używa teraz szybkich ścieżek inline z wolną ścieżką w **C** (w zwykłym kodzie wolna ścieżka jest w Z#); `zi_truthy_c` analogicznie.
- **`napis . napis`**: szybka ścieżka w C (`zv_concat`), Z# (`zs_ops_concat`) dla pozostałych typów — wynik funkcji Z# był przy powrocie kopiowany jeszcze raz (promocja ramki). Stress test: 1,10 s → 0,87 s (C: ok. 0,7 s). Dopisywanie do napisu nadal O(n²) jak w C (napisy są niemutowalne i bez liczników odwołań, więc rezerwa pojemności nie jest bezpieczna).
- **Nieobsłużony wyjątek w Z#**: `zs_ops_uncaught` (`text.zsharp`) formatuje komunikat i zapisuje go na stderr przez `Raw.syscall`; `zs_reraise` woła go przez `zs_uncaught_hook`, rejestrowany w `main` (`emit_c`, tryb z). Obiekty-wyjątki użytkownika wypisuje nadal C. `emit_llvm` hooka nie rejestruje. Test: `tests/rt_uncaught.sh` (stdout, stderr, kod wyjścia — c = z).
- **`Raw.find` w Z#** (`zs_raw_find`, `rawz.zsharp`): skan liniowy do 8 elementów lub gdy indeks jeszcze nie istnieje, dalej sondowanie `ZArr.idx`. Test: `tests/rt_find_parity` (pozycje z indeksem zbudowanym przez C zgadzają się).
  **Poprawka:** `zs_ops_hash_key` używał standardowej bazy FNV-1a (`0xcbf29ce484222325`), a `hash_key` w C ma bazę `1469598103934665603` — Z# dopasowane do C (wartości w `rt_ops_parity` przeliczone).
- **`emit_llvm`**: ścieżki liczbowe inline dla `+ - * / % & | ^ << >> == != < > <= >=` (int z kontrolą przepełnienia, float i mieszane jako `double`, NaN jak w C), `truthy` (bool/int inline), `-`/`~`; wolne ścieżki, konstruktor wyjątku i `truthy` w Z# (poza `zs_ops_*`), funkcje `zs_*` bez `zs_line` (błędy niosą linię wołającego). Benchmark LLVM: 0,38 s → 0,345 s; `tests/rt_ops_lines.sh` i `tests/rt_uncaught.sh` przechodzą też z `ZZC=zsc`.
- **Nie przeniesione:** `echo` (to cienka warstwa nad buforem stdio — cała logika konwersji jest już w Z#; własny bufor w Z# rozjechałby kolejność z innymi zapisami C), `zs_init`/`argv` (arena ZAMM musi istnieć przed pierwszym kodem Z#; `ZS_ARG0` ustawia launcher).
- **Wyniki:** rdzeń 28/28 (z, LLVM 21), pod ASan/UBSan czysto, konformancja `zzc` i `zsc` po 26/0, zestawy `zst` i `zsi` bez FAIL.

## Sesja: typy w Z#, `catch` w Z#, arytmetyka `Raw` w Z#

Wersje bez zmian.

- `zs_ops_chk` (`runtime/ops.zsharp`): sprawdzanie typów argumentów i wartości zwracanych (odpowiednik `zv_chk`). `emit_c` w trybie `z` sprawdza tag inline, a promocję int->float i błąd robi w Z#.
- `zs_ops_exc_is`: filtr `catch (Error ...)` (odpowiednik `zv_exc_is`) w `emit_c`.
- `runtime/rawz.zsharp`: `addw subw mulw shru divs mods loadf storef` (status `both`). Emitery nadal wstawiają `zi_*` z C.
- Testy: `tests/rt_chk_parity` (`c` i `z` identyczne), `tests/rt_raw_arith_parity` (tylko tryb `z`).
- Inwentarz: **174 / 203 `both` (85,7%)**, 29 tylko w C (wszystkie `Raw`); usunięte z C: 0.
- Linie (bez pustych, komentarzy, `ucd_data`, `main.zsharp`): Z# 4596, C 2125 (68.4% Z#).
- Nie zrobione: `emit_llvm` nadal woła `zv_chk` i `zv_exc_is` z C.

## Sesja: wersje C wyłączane z buildów `zzc` (`ZS_NO_PORTED`)

Wersje bez zmian.

- `runtime/native/zs_rt.c`: 141 funkcji ze 157 (inwentarz bez `Raw`) w `#ifndef ZS_NO_PORTED`; `zzc` przekazuje `-DZS_NO_PORTED` w trybie `z`.
- W C zostają wywoływane przez runtime w Z#: `substr`, `array_slice`, `Math.pow`, `Math.round`, `Socket` (TLS / uchwyty C) i inne z odwołaniami w C.
- `ZS_RT=c`, `zsc`, `zsi`, `zst`: C bez zmian, status w inwentarzu nadal `both`.
- Nowy test `tests/rt_link_all`: każda funkcja inwentarza (poza `Raw`, `getmessage`/`throw` przez składnię) linkuje się z przyciętym runtime.

## Sesja: kolejne funkcje C wyłączone, `ZS_NO_PORTED` w `zsc`

Wersje bez zmian.

- Wyłączone 146 ze 157 funkcji (`zzc` i `zsc` w trybie `z`); w C zostaje 11 funkcji `Socket` (TLS / uchwyty C).
- `zs_ops_pow` i wrappery `substr` nie wołają C; `zs_fmt_fixed` zaokrągla bez `Math.round`; `array_slice` doklejane w drugim przebiegu (`lateNames`, argumenty variadic i `zs_call`).
- Funkcje usunięte ze źródeł C: 0.

## Sesja: typy i `catch` w Z# także w `zsc`, spis rdzenia C

Wersje bez zmian.

- `emit_llvm` w trybie `z` woła `zs_ops_chk` i `zs_ops_exc_is` (tag sprawdzany inline).
- Nowy `runtime/CORE.md`: rdzeń spoza `PORT.md`, 21 z 65 symboli ma odpowiednik w Z#.

## Sesja: liście runtime'u bez aren ZAMM (`zzc`)

Wersje bez zmian.

- `emit_c`: `zs_ops_at/truthy/exc_is/isnum/str_eq/key_eq/f/num` bez `zs_enter`/`zs_leave`. Mikrobenchmark warunków (float/napis/tablica): 0,36 s -> 0,26 s.
- Pomiar: odczyt tablicy przez Z# był ok. 4x wolniejszy od C (1,11 s wobec 0,27 s; bez aren w prototypie 0,67 s), więc `zv_index` zostaje w C.
- `emit_llvm` bez tej optymalizacji.

## Sesja: usunięte z C wersje 146 funkcji przepisanych na Z#

Wersje bez zmian.

- `runtime/native/zs_rt.c`: usunięte 146 funkcji `b_*`/`m_*` (status w `PORT.md`: `z`). Z inwentarza w C zostaje 11 funkcji `Socket` (`both`) i 29 `Raw` (`c`); 17 `Raw` ma też wersję w Z#.
- **Zmiana niezgodna:** `ZS_RT=c` nie jest już obsługiwane przez `zzc` i `zsc` (czytelny błąd). `zsi`/`zst` nadal używają go wewnętrznie tylko przy linkowaniu.
- `check.yml`: usunięte zdublowane kroki `ZS_RT=z`.
- Do poprawy: skrypty `tests/rt_uncaught` i `tests/rt_ops_lines` porównują `c` z `z` i nie zadziałają.

## Sesja: gniazda i TLS tylko w Z#, sprzątanie `zs_rt.c`

Wersje bez zmian.

- Usunięte z C 11 funkcji `m_Socket_*` i ich martwe odgałęzienia w `net.zsharp`; status `z` ma już 157/157 funkcji inwentarza bez `Raw`.
- Usunięte osierocone funkcje `static` (TLS, adresy, zadania, kanały, system) z `runtime/native/zs_rt.c`.
- `tests/rt_ops_lines` i `tests/rt_uncaught`: porównują wynik z plikiem `.expected` nagranym z dawnego runtime'u C (zamiast `ZS_RT=c`).
- TLS sprawdzony na lokalnym `openssl s_server` (certyfikat zaufany i niezaufany).

## Sesja: szybsze funkcje napisowe w Z#

Wersje bez zmian.

- `index_of`, `split`, `trim`, `upper`/`lower`, `chars`, `intval` czytają bajty `ZStr` bezpośrednio (bez `System.bytes`); wyszukiwanie przez `memmem` (`Raw.call`).
- Mikrobenchmark (ms, dawne C / przed / po): index_of 6/774/6, upper 9/244/10, intval 7/71/14, trim 8/81/16, split 15/139/27, chars 33/123/65.
- Nadal wolniejsze niż dawne C m.in.: `sort` (~4x), `Math.floor` (~3x), `replace` (~3x), `in_array` (~2x).
- Nowy test `tests/rt_str_fast` (wzorzec z dawnego runtime'u C).

## Sesja: kolejne przyspieszenia runtime'u w Z#

Wersje bez zmian.

- `ord`, `chr`, `is_*`, `starts_with`, `ends_with`, `join` (same napisy) i `replace` bez zamiany napisów na tablice bajtów / kopii pośrednich.
- `Math.floor/ceil/abs`, `has_key` i pomocniki walidacji bez aren ZAMM.
- Mikrobenchmark (ms, dawne C / przed / po): is_digit 6/84/10, ord 6/64/10, chr 16/53/21, join 6/31/10, starts_with 4/14/8, ends_with 4/16/6, replace 5/14/13, Math.floor 6/16/15.
- `tests/rt_str_fast` rozszerzony, zgodny z dawnym runtime'em C.

## Sesja: poprawki zgodności runtime'u w Z# z dawnym C

Wersje bez zmian.

- `zs_need_arr/str/int` rzucają `Error` (nie `Exception`) z komunikatami jak w C, więc `catch (Error $e)` znów je łapie.
- `contains` zgłasza błędy pod własną nazwą; `floatval` czyta całkowity zapis szesnastkowy.
- Testy: nowy `tests/rt_argerr_parity`; `tests/nomain.rc`; wzorce `rt_value_parity` i `std/toml` zgodne z dawnym C.

## Sesja: 80% linii runtime'u w Z# (usunięty martwy kod C)

Wersje bez zmian. Wzrost z 79,1% na 80,0% pochodzi wyłącznie z usunięcia martwego kodu, nie z nowych przepisań.

- `include/zs_native.h`: usunięte 157 deklaracji funkcji bez definicji oraz `zv_chk`, `zv_exc_is`.
- `native/zs_rt.c`: usunięte `zv_chk`, `zv_exc_is` i pozostałości po zadaniach/kanałach, gniazdach i TLS.
- Linie (bez pustych, komentarzy, `ucd_data`, `main.zsharp`): Z# 4652, C 1163.
