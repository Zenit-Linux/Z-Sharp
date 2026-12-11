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
| nieustawione / `c` | domyślnie: wbudowane z `runtime/native/zs_rt.c` |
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
