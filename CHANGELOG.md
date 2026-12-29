# Zmiany (wersja Z# 0.3.0)

## Sesja: 80% linii runtime'u w Z# (usunięty martwy kod C)

Wersje bez zmian. Wzrost z 79,1% na 80,0% pochodzi wyłącznie z usunięcia martwego kodu, nie z nowych przepisań.

- `include/zs_native.h`: usunięte 157 deklaracji funkcji bez definicji oraz `zv_chk`, `zv_exc_is`.
- `native/zs_rt.c`: usunięte `zv_chk`, `zv_exc_is` i pozostałości po zadaniach/kanałach, gniazdach i TLS.
- Linie (bez pustych, komentarzy, `ucd_data`, `main.zsharp`): Z# 4652, C 1163.

## Sesja: poprawki zgodności runtime'u w Z# z dawnym C

Wersje bez zmian.

- `zs_need_arr/str/int` rzucają `Error` (nie `Exception`) z komunikatami jak w C, więc `catch (Error $e)` znów je łapie.
- `contains` zgłasza błędy pod własną nazwą; `floatval` czyta całkowity zapis szesnastkowy.
- Testy: nowy `tests/rt_argerr_parity`; `tests/nomain.rc`; wzorce `rt_value_parity` i `std/toml` zgodne z dawnym C.

## Sesja: kolejne przyspieszenia runtime'u w Z#

Wersje bez zmian.

- `ord`, `chr`, `is_*`, `starts_with`, `ends_with`, `join` (same napisy) i `replace` bez zamiany napisów na tablice bajtów / kopii pośrednich.
- `Math.floor/ceil/abs`, `has_key` i pomocniki walidacji bez aren ZAMM.
- Mikrobenchmark (ms, dawne C / przed / po): is_digit 6/84/10, ord 6/64/10, chr 16/53/21, join 6/31/10, starts_with 4/14/8, ends_with 4/16/6, replace 5/14/13, Math.floor 6/16/15.
- `tests/rt_str_fast` rozszerzony, zgodny z dawnym runtime'em C.

## Sesja: szybsze funkcje napisowe w Z#

Wersje bez zmian.

- `index_of`, `split`, `trim`, `upper`/`lower`, `chars`, `intval` czytają bajty `ZStr` bezpośrednio (bez `System.bytes`); wyszukiwanie przez `memmem` (`Raw.call`).
- Mikrobenchmark (ms, dawne C / przed / po): index_of 6/774/6, upper 9/244/10, intval 7/71/14, trim 8/81/16, split 15/139/27, chars 33/123/65.
- Nadal wolniejsze niż dawne C m.in.: `sort` (~4x), `Math.floor` (~3x), `replace` (~3x), `in_array` (~2x).
- Nowy test `tests/rt_str_fast` (wzorzec z dawnego runtime'u C).

## Sesja: gniazda i TLS tylko w Z#, sprzątanie `zs_rt.c`

Wersje bez zmian.

- Usunięte z C 11 funkcji `m_Socket_*` i ich martwe odgałęzienia w `net.zsharp`; status `z` ma już 157/157 funkcji inwentarza bez `Raw`.
- Usunięte osierocone funkcje `static` (TLS, adresy, zadania, kanały, system) z `runtime/native/zs_rt.c`.
- `tests/rt_ops_lines` i `tests/rt_uncaught`: porównują wynik z plikiem `.expected` nagranym z dawnego runtime'u C (zamiast `ZS_RT=c`).
- TLS sprawdzony na lokalnym `openssl s_server` (certyfikat zaufany i niezaufany).

## Sesja: usunięte z C wersje 146 funkcji przepisanych na Z#

Wersje bez zmian.

- `runtime/native/zs_rt.c`: usunięte 146 funkcji `b_*`/`m_*` (status w `PORT.md`: `z`). Z inwentarza w C zostaje 11 funkcji `Socket` (`both`) i 29 `Raw` (`c`); 17 `Raw` ma też wersję w Z#.
- **Zmiana niezgodna:** `ZS_RT=c` nie jest już obsługiwane przez `zzc` i `zsc` (czytelny błąd). `zsi`/`zst` nadal używają go wewnętrznie tylko przy linkowaniu.
- `check.yml`: usunięte zdublowane kroki `ZS_RT=z`.
- Do poprawy: skrypty `tests/rt_uncaught` i `tests/rt_ops_lines` porównują `c` z `z` i nie zadziałają.

## Sesja: liście runtime'u bez aren ZAMM (`zzc`)

Wersje bez zmian.

- `emit_c`: `zs_ops_at/truthy/exc_is/isnum/str_eq/key_eq/f/num` bez `zs_enter`/`zs_leave`. Mikrobenchmark warunków (float/napis/tablica): 0,36 s -> 0,26 s.
- Pomiar: odczyt tablicy przez Z# był ok. 4x wolniejszy od C (1,11 s wobec 0,27 s; bez aren w prototypie 0,67 s), więc `zv_index` zostaje w C.
- `emit_llvm` bez tej optymalizacji.

## Sesja: typy i `catch` w Z# także w `zsc`, spis rdzenia C

Wersje bez zmian.

- `emit_llvm` w trybie `z` woła `zs_ops_chk` i `zs_ops_exc_is` (tag sprawdzany inline).
- Nowy `runtime/CORE.md`: rdzeń spoza `PORT.md`, 21 z 65 symboli ma odpowiednik w Z#.

## Sesja: kolejne funkcje C wyłączone, `ZS_NO_PORTED` w `zsc`

Wersje bez zmian.

- Wyłączone 146 ze 157 funkcji (`zzc` i `zsc` w trybie `z`); w C zostaje 11 funkcji `Socket` (TLS / uchwyty C).
- `zs_ops_pow` i wrappery `substr` nie wołają C; `zs_fmt_fixed` zaokrągla bez `Math.round`; `array_slice` doklejane w drugim przebiegu (`lateNames`, argumenty variadic i `zs_call`).
- Funkcje usunięte ze źródeł C: 0.

## Sesja: wersje C wyłączane z buildów `zzc` (`ZS_NO_PORTED`)

Wersje bez zmian.

- `runtime/native/zs_rt.c`: 141 funkcji ze 157 (inwentarz bez `Raw`) w `#ifndef ZS_NO_PORTED`; `zzc` przekazuje `-DZS_NO_PORTED` w trybie `z`.
- W C zostają wywoływane przez runtime w Z#: `substr`, `array_slice`, `Math.pow`, `Math.round`, `Socket` (TLS / uchwyty C) i inne z odwołaniami w C.
- `ZS_RT=c`, `zsc`, `zsi`, `zst`: C bez zmian, status w inwentarzu nadal `both`.
- Nowy test `tests/rt_link_all`: każda funkcja inwentarza (poza `Raw`, `getmessage`/`throw` przez składnię) linkuje się z przyciętym runtime.

## Sesja: typy w Z#, `catch` w Z#, arytmetyka `Raw` w Z#

Wersje bez zmian.

- `zs_ops_chk` (`runtime/ops.zsharp`): sprawdzanie typów argumentów i wartości zwracanych (odpowiednik `zv_chk`). `emit_c` w trybie `z` sprawdza tag inline, a promocję int->float i błąd robi w Z#.
- `zs_ops_exc_is`: filtr `catch (Error ...)` (odpowiednik `zv_exc_is`) w `emit_c`.
- `runtime/rawz.zsharp`: `addw subw mulw shru divs mods loadf storef` (status `both`). Emitery nadal wstawiają `zi_*` z C.
- Testy: `tests/rt_chk_parity` (`c` i `z` identyczne), `tests/rt_raw_arith_parity` (tylko tryb `z`).
- Inwentarz: **174 / 203 `both` (85,7%)**, 29 tylko w C (wszystkie `Raw`); usunięte z C: 0.
- Linie (bez pustych, komentarzy, `ucd_data`, `main.zsharp`): Z# 4596, C 2125 (68.4% Z#).
- Nie zrobione: `emit_llvm` nadal woła `zv_chk` i `zv_exc_is` z C.

## Nieopublikowane (bez zmiany wersji)
- **Wydajność i Z#**: `foreach`/`zv_index` inline, `Raw.divs/mods`, szybkie ścieżki w `zs_ops_*`, szybka ścieżka `napis . napis`, nieobsłużony wyjątek w Z# (`zs_ops_uncaught`), `Raw.find` w Z# (`zs_raw_find`), `emit_llvm`: ścieżki liczbowe/truthy/konstruktor wyjątku/linie błędów. Poprawka bazy FNV w `zs_ops_hash_key` (zgodność z C).
- **`zst`: usunięty cel `c`**; `emit_llvm`: analiza pożyczania argumentów (pamięć w trybie Z# pod LLVM jak w GCC); `scripts/build-zsllvm.sh`, naprawa JIT w `zsllvm.c` (LLVM-C 21); poprawione wywołania konformancji w testach `zst`/`zsc`; odświeżony `tests/std/toml.out`.
- **Konstruktory wartości inline, konstruktor wyjątku w Z#, `tests/rt_stress`, seria pod ASan/UBSan; naprawa UB w `arr_put` (klucz `INT64_MAX`).**
- **Tablice Unicode w C wyłączone w trybie domyślnym** (`-DZS_NO_UCD` dodawane przez `zzc`; tryb `c` bez zmian).
- **Operatory w trybie Z#**: szybka ścieżka inline (`zi_f_*`) + wolna ścieżka `zs_ops_*` (komunikaty z linią wołającego); `emit_llvm`: intrinsiki `Raw` i szybkie ścieżki int; `Raw.gcAlloc` do 4 GiB (naprawa konkatenacji dużych napisów); `zsi`/`zst` linkują w trybie `c`; `extern` zastępuje wbudowaną funkcję prelude. Testy: `rt_ops_line_parity`, `rt_ops_lines.sh`, `rt_bigstr`.
- **Intrinsiki `Raw` w `emit_c`**: 20 prymitywów jako `zi_*` inline w `zs_native.h`; test `tests/rt_raw_intrinsics`.
- **Tryb domyślny runtime'u to Z#** (`ZS_RT=c` = natywny C). Nowy `runtime/text.zsharp` (zamiana na tekst, `.`, `.=`, `echo` w Z#), przebieg `value_rw` podmienia je w trybie `z`; test `tests/rt_text_parity`. Samohostowanie `zzc` w trybie Z# daje identyczny C.
- **Runtime w Z#**: nowe intrinsiki `Raw.addw/subw/mulw/shru`; `runtime/ops.zsharp` (operatory wartości, `hash_key`, `norm_key`: 20 funkcji wewnętrznych C w Z#), `runtime/rawz.zsharp` (9 prymitywów `Raw` w Z#),
  `lib/prelude.zsharp` (`zFiles()`, `internalNames()`), `lib/ir.zsharp` (arność), `runtime/include/zs_native.h`, `runtime/PORT.md` (+4 `c`, 9 × `c` → `both`), regeneracja `lib/embedded.zsharp`.
  Testy: `tests/rt_ops_parity`, `tests/rt_rawz_parity` (`ZS_RT=z`). Weryfikacja kompilatorem `zzc` zbudowanym ze źródeł; pełna seria `rt_*_parity` i `conformance` bez regresji w trybach `c` i `z`. Szczegóły: `docs/RUNTIME.md`.

## Z# 0.3.0 — runtime 100% w Z#, kolekcje w preludium, naprawy (wersje: Z# 0.3.0; zsi, zzc 0.2.0; zsc, zst 0.1.0; Z# Tools 0.0.1)
- **Przepisywanie runtime'u: 112 → 157 funkcji `both`, czyli 157 / 157 = 100% logiki** (miara „bez prymitywów `Raw`”; cel `goal_percent = 100` w `runtime/PORT.md`,
  sprawdzany przez `runtime_status.zsharp --goal`). Z prymitywami `Raw` w mianowniku: 157 / 197 = 79% — 40 prymitywów `Raw` to intrinsiki kompilatora/rdzeń
  (przełączanie kontekstu, FFI, dostęp do wartości), które z definicji nie są „przepisywalne”. W C zostaje wyłącznie ten rdzeń i dane Unicode.
- **Nowe prymitywy `Raw`** (rdzeń pod runtime w Z#): `tag`, `payload`, `val` (rozbieranie/składanie wartości V), `gcAlloc`, `raise`, `stat`, `pin`, `gget`/`gset`
  (trwałe sloty-korzenie), `find` (wyszukiwanie klucza), FFI `dlopen`/`dlsym`/`call`, współprogramy `coNew`/`coResume`/`coYield`/`coCur`/`coResult`/`coExc`/`coFree`.
- **`runtime/z/value.zsharp`** (nowy): `typeof`, `is_*`, `count`, `strlen`, `substr`, obiekty (`zs_obj_*`), domknięcia (`zs_mkfn`, `zs_fn_*`), `zs_no_*`,
  `getMessage` i `throw <wyrażenie>` (`zs_getmessage`, `zs_throw_v`), stan statyczny `zs_sget`/`zs_sset`. Bilans rc taki jak w C pilnuje `tests/rt_value_parity.zsharp`.
- **`runtime/z/task.zsharp`** (nowy): **Task i Channel w Z#** — stany, kolejka gotowych (round-robin jak `ts_block`), czasomierze, zakleszczenia, anulowanie,
  kanały z buforem i bez. Model asymetryczny: pętla harmonogramu działa na stosie głównym, w C zostaje tylko przełączanie kontekstu (`Raw.co*`). Stan skalarny w pamięci
  `Raw` (nie w tablicach Z#, bo odczyt łańcuchowy dupuje tablice i kolejne zapisy by je kopiowały). Testy: `tests/conc/tasks`, `net_tasks`, `tasks_stress` (parytet C/Z).
- **TLS w Z#**: `Socket.tlsConnect` (libssl przez `Raw.dlopen/dlsym/call`, weryfikacja łańcucha i nazwy hosta, obsługa SSL w `zs_recv_raw`/`zs_send_all`/`close`); komunikaty
  błędów identyczne z wersją C (sprawdzone na żywo i na lokalnym serwerze nie-TLS).
- **`System.gc` / `System.gcStats`** w Z# (`Raw.stat`).
- **`lib/link.zsharp`**: drugi przebieg preludium po desugarze klas i domknięć (`prelude_late`), podmiana `getMessage`/`throw` (`value_rw`), przekierowanie `Task.*`/`Channel.*`/`System.sleep`
  w kodzie runtime'u na wersje Z# i iteracja do ustabilizowania (`task_pass`); `lib/closures.zsharp`: `Task.spawn` po przepisaniu (`zsm_Task_spawn`) nadal rejestruje dyspozytor.
- **Prelude — funkcje kolekcji (język)**: `first`, `last`, `take`, `drop`, `clamp`, `unique`, `flatten`, `zip`, `chunk`, `group_by`, `partition`, `min_of`, `max_of`
  (dostępne bez importu; nie kolidują z wbudowanymi PHP/JS/C++ celów `zst`). Test: `tests/m3/prelude_collections.zsharp`.
- **Wersje**: Z# 0.2.0 → 0.3.0 (`Z#.toml`, wrapper, CI, instalator HackerOS, strona, README, VERSIONING, STATUS). `System.version()` zwraca `0.3.0` (C, Z#, runtime'y `zst`);
  komunikaty „backend natywny 0.0.1” → „0.3”.
- **Naprawy**:
  - `System.resolveImport` (C i Z#): wpis `Workspace.x` czytany tylko z sekcji `[workspace.members]` (wcześniej `edition = "0.2"` z `[package]` zasłaniało moduł `Workspace.edition`; starsze kompilatory nie budowały tego repo).
  - Źródła runtime'u w Z# przeniesione do `runtime/z/` (generator `embedded.zsharp`, linker i testy ich tam oczekują).
  - `stdlib/sh.zsharp`: `round(...)` → `Math.round(...)` (`Std.Sh` nie kompilował się natywnie).
  - `tests/std/toml.out` (brakujący końcowy pusty wiersz), `tests/std/sh_posix.out` (`Sh.rev("żółw")` = „włóż”).
  - `scripts/runtime_status.zsharp`: liczy też `runtime/z`, podaje miarę „bez Raw”, flaga `--goal`.
- **Pamięć trybu Z naprawiona**: kompilator zbudowany w trybie Z zużywa tyle pamięci co w trybie C (regex 18 MB zamiast 734 MB, `sh_posix` 63 MB zamiast OOM >3,8 GB); samohosting Z→Z działa
  (`zzc` zbudowany w trybie Z przez `zzc` zbudowany w trybie Z: seria zgodności 27/27). Dwie przyczyny:
  - `join` i `replace` w Z# sklejały wynik przez `.=` w pętli (każde sklejenie = pełna kopia w arenie, którą zwalnia dopiero koniec ramki; `replace` dodatkowo kopiował napis do tablicy bajtów V).
    Teraz długość wyniku liczona z góry i jeden bufor (`zs_cat`, `zs_mem_eq`); test `tests/rt_string_parity.zsharp`.
  - **„Pożyczanie” argumentów** w emiterze C (`lib/emit_c.zsharp`: `borrowOf`/`argsFor`): parametr, którego funkcja nie zapisuje i nie przekazuje dalej bez dupa, oddawany jest jako zmienna
    lokalna wołającego, bez `zv_dup` (rc++), więc `count($t)` nie powoduje już kopiowania `$t` przy następnym zapisie. Włączone przy `ZS_RT=z` albo `ZS_BORROW=1` (domyślnie wyłączone,
    tryb C bez zmian); `ZS_BORROW_DEBUG=1` wypisuje decyzje. Test `tests/rt_borrow_parity.zsharp` (zapis do parametru, `?:`/`??`, return, ten sam argument dwa razy, zapis w sąsiednim argumencie).
    Skutek uboczny: zwykły kod użytkownika z `ZS_BORROW=1` nie ma kwadratowego zużycia pamięci przy wzorcu „dopisz do tablicy, wywołaj funkcję czytającą”.
- **`Raw.find(tablica, klucz)`**: wyszukiwanie klucza przez indeks haszujący; `has_key` w Z# i wyszukiwanie pól obiektu są O(1) (wcześniej liniowe: `has_key` 87 ms → 2 ms na 2·10⁴ wywołań).
- **Rozszerzenie runtime'u (`runtime/z/ext.zsharp`, nowe, w OBU trybach)**: `format` (sprintf: `%s %d %i %f %x %X %o %b %c %%`, flagi `- 0 + spacja`, szerokość, precyzja), `capitalize`, `center`, `truncate`,
  `lines`, `words`, `count_of`, `product`, `mean`, `median`, `merge`, `diff`, `intersect`, `pluck`, `sort_by`, `find_index`, `count_by`, `index_by`, `fill`. Linkowane na żądanie
  (`prelude.extNames/extSource`); test `tests/m3/prelude_ext.zsharp` (C, Z i cel JS `zst`). `%f` zaokrągla połówki od zera (printf w C: do parzystej).
- **Duplikaty usunięte**: `zs_f_inf` (pow.zsharp) i `zs_ascii_lower` (resolve.zsharp) — zostały po jednej definicji w `runtime/z`.
- **Znane ograniczenia**: (1) Domyślny tryb (`ZS_RT` nieustawione) używa runtime'u w C — Z# jest wersją równoległą, sprawdzaną testami parytetu. Tryb Z jest wolniejszy (pomiar:
  `count`/`strlen` 2,5×, `substr` 15×, `join` 6×, `replace` 40×), więc nie jest domyślny. (2) Porównanie rc: wersje `zs_obj_set/put` w Z# ręcznie kompensują dup argumentu, dlatego nie biorą udziału w pożyczaniu.
- **Weryfikacja**: kompilator `zzc` zbudowany ze źródeł z opublikowanej binarki `zzc`; testy parytetu C/Z (`rt_*_parity`, `rt_value_parity`, `conc/*`), seria zgodności 26/26 (`zzc`).

## Runtime w Z# — faza 2, część 4: `Math.pow`, `dump`, `System.sleep`, `System.resolveImport` (wersje komponentów bez zmian)
- **Postęp**: 108 → **112 z 177** w stanie `both` (**61,0% → 63,3%**); `Math` 87% → 100%, `System` 84% → 92%, wbudowane 58% → 59%. Bez prymitywów `Raw`: 112 / 157 = 71,3%.
- **`runtime/z/pow.zsharp`** (nowy): `Math.pow` — część całkowita jak `zv_pow` (z wykrywaniem przepełnienia int64), część zmiennoprzecinkowa: reguły C99 dla wartości szczególnych i `exp(y·ln x)` w arytmetyce double-double
  (~100 bitów; Dekker bez FMA). Wynik poprawnie zaokrąglony, także podnormalny (zaokrąglenie wprost do 2^-1074). Stałe jako bity IEEE (`Raw.fromBits`), bez zależności od parsera literałów.
- **`runtime/z/resolve.zsharp`** (nowy): `System.resolveImport` — te same kroki co w C (Workspace.x przez `Z#.toml` w katalogu i rodzicach, także w `./Z-Sharp`; `Std.x` przez `ZS_STD`/`ZS_HOME`; katalog, cwd, `ZS_PATH`).
- **`runtime/z/builtins.zsharp`**: `dump` (format zrzutu jak `text_into` w trybie zrzutu: napisy z escapowaniem, tablice z kluczami, obiekty/funkcje przez `"" . $v`). **`runtime/z/sys.zsharp`**: `System.sleep` (+ syscall `nanosleep`).
- **`lib/prelude.zsharp`**: `ported()` +`dump`; `portedModules()` +3; `zFiles()` +`pow.zsharp`, `resolve.zsharp`. **`lib/embedded.zsharp`** zregenerowany. `runtime/PORT.md`: 4 pozycje `c` → `both`.
- **Testy/CI**: `tests/rt_misc_parity.zsharp` + `.out` (`zsc`, `zzc`, oba tryby) w zadaniu `rt-parity`.
- **Weryfikacja** (interpreter podzbioru Z# w Pythonie na prawdziwym `zs_rt.c`): `Math.pow` — 570 porównań z C bit w bit (wartości szczególne 23×23, granice int64, błędy) oraz **17 707 losowych wejść w 6 reżimach**
  (szerokie x, x bliskie 1 z wykładnikiem do 1e15, wyniki przy granicy przepełnienia, wyniki podnormalne, ujemne x, wykładniki ułamkowe) względem referencji Decimal 90 cyfr — **0 różnic**;
  pomiar glibc: 0,09% losowych wejść poza poprawnym zaokrągleniem, więc zgodność bitowa z nim nie jest możliwa (opisane w `docs/RUNTIME.md`). `dump` — 321 wartości (w tym 300 losowych zagnieżdżonych) względem C,
  `resolveImport` — 25 scenariuszy (Workspace, Std, ZS_PATH z pustymi elementami, błędy), `sleep` — czas; razem 349 porównań, 0 różnic.
- **Granica możliwego bez zmian w kompilatorze**: pozostałe 65 funkcji w C to 20 prymitywów `Raw`, `Task`/`Channel` (przełączanie stosów), 27 wbudowanych wymagających wnętrza wartości, `gc*` i `tlsConnect`.
  Próba zbudowania kompilatora w środowisku nie powiodła się: repozytorium na GitHubie nie zawiera `bootstrap/` ani ziaren, nie ma wydań z binarkami, a w sandboxie brak LLVM — zmiany w emiterach nie mogły być sprawdzone, więc ich nie wprowadzono.

## Runtime w Z# — faza 2, część 3: `Socket`, `System.localOffset`, `read_line` (wersje komponentów bez zmian)
- **Postęp**: 91 → **108 z 177** funkcji inwentarza w stanie `both` (**51,4% → 61,0%**); `Socket` 0 → 93% (15 z 16, poza `tlsConnect`), `System` 80% → 84%, wbudowane 56% → 58%. Bez prymitywów `Raw`: 108 / 157 = 68,8%.
  Pozostałe 69 w C: 20 prymitywów `Raw`, `Task` 8, `Channel` 7 (przełączanie stosów wymaga intrinsików kompilatora), 28 wbudowanych wymagających wnętrza wartości (`count`, `strlen`, `typeof`, `is_*`, `substr`, obiekty…),
  `Math.pow`, `System.sleep/resolveImport/gc/gcStats`, `Socket.tlsConnect`.
- **`runtime/z/net.zsharp`** (nowy): `Socket.resolve/tcpConnect/tcpListen/accept/read/write/close/setTimeout/udpBind/sendTo/recvFrom/localAddr/peerAddr/readBytes/writeBytes` na `Raw.syscall`.
  Uchwyty Z# >= 1048576, uchwyty C (np. z `tlsConnect`) przekazywane do C. Z żyjącymi zadaniami oczekiwanie oddaje sterowanie (`System.sleep(1)` + `ppoll`), bez zadań blokuje jak w C.
  Własny resolver: liczbowy (`inet_aton`/`inet_pton`/`inet_ntop` jak w glibc), `/etc/hosts` (`ZS_HOSTS`), DNS po UDP wg `/etc/resolv.conf` (`ZS_RESOLV_CONF`; A i AAAA), kolejność wg reguły 6 RFC 6724.
  Dopełnianie niepełnej sekwencji UTF-8 w `read`, limity i komunikaty błędów jak w C.
- **`runtime/z/tz.zsharp`** (nowy): `System.localOffset` — plik TZif v2+ (przejścia 64-bitowe + końcówka POSIX), zapis POSIX TZ (`M`, `J`, `n`, czasy ze znakiem, `<+03>`), TZ/`:nazwa`/`/etc/localtime`/`TZDIR` jak `tzset`,
  w tym cecha glibc dla lat <= 1970 (początek roku = epoka).
- **`runtime/z/sys.zsharp`**: `read_line` i `System.stdinRead` na wspólnym buforze stdin 64 KB; nowe numery wywołań (`socket`, `connect`, `accept`, `sendto`, `recvfrom`, `shutdown`, `bind`, `listen`, `getsockname`, `getpeername`, `setsockopt`, `getsockopt`, `fcntl`).
- **`runtime/z/errno.zsharp`**: tablica rozszerzona do wszystkich 131 kodów glibc (było 52).
- **`lib/prelude.zsharp`**: `ported()` +`read_line`; `portedModules()` +16 funkcji; `zFiles()` +`net.zsharp`, `tz.zsharp`. **`lib/embedded.zsharp`** zregenerowany. `runtime/PORT.md`: 17 pozycji `c` → `both`.
- **Testy/CI**: `tests/rt_net_parity.zsharp` (pętla zwrotna: TCP w obie strony, UDP, błędy, UTF-8 na granicy odczytu) i `tests/rt_tz_parity.zsharp` (+ `.out`), dopisane do zadania `rt-parity` w `.github/workflows/check.yml` (`zsc`, `zzc`, oba tryby).
- **Weryfikacja** (jak poprzednio: interpreter podzbioru Z# w Pythonie na prawdziwym `zs_rt.c`): `Socket` — 57 porównań z C (resolve 20 adresów i 9 błędów, TCP Z#↔C w obie strony, UDP, `readBytes`/`writeBytes`, limity czasu, EOF,
  `Connection refused`, `Address already in use`, uchwyty C przez Z#) oraz resolver na lokalnym serwerze DNS (hosts, CNAME, NXDOMAIN, brak odpowiedzi) — 0 różnic; `localOffset` — **14 473 porównań z `localtime_r` glibc, 0 różnic**
  (28 stref z bazy tzdata, 22 zapisy POSIX/ścieżki, przejścia DST, daty od 1906 do 2100+ i skrajne); `read_line` — 25 przypadków (CRLF, brak końca linii, NUL, bajty niepoprawne w UTF-8, linie > 64 KB, mieszanie z `stdinRead`).
  Dodatkowo regresja: 2671 porównań wcześniej przepisanych wbudowanych, `rt_parity`, `rt_ucd_parity`, `rt_sys_parity`, `rt_proc_parity` w trybie Z#.
- **Uwaga**: kod Z# nadal nie był uruchomiony przez prawdziwy `zsc/zzc` (brak ziarna) — pierwszy przebieg CI jest właściwą weryfikacją; `.out` nowych testów wyprowadzono z interpretera (tryb Z# = tryb C tam, gdzie C da się wywołać bez wyjątków).

## Runtime w Z# — faza 2, część 2: `Process`, `System.*`, bajty plików, `intval`/`boolval` (wersje komponentów bez zmian)
- **Postęp**: 71 → **91 z 177** funkcji inwentarza w stanie `both` (**40,1% → 51,4%**); `Process` 0 → 100%, `System` 24% → 80%, `File` 84% → 100%, wbudowane 53% → 56%. Tabela historii: `docs/RUNTIME.md`.
- **`runtime/z/proc.zsharp`** (nowy): `Process.exec/run` na `Raw.syscall` — `clone(SIGCHLD)`, `execve` z wyszukiwaniem w `PATH` jak `execvp` z glibc (EACCES/ENOENT/ESTALE/ENOTDIR/ENODEV/ETIMEDOUT dalej, ENOEXEC przez `/bin/sh`),
  `wait4`, `pipe2` + `ppoll`; komunikat „polecenie: opis błędu” i kod 127 w potomku jak w C. Wszystko, czego potrzebuje potomek, jest przygotowane przed rozwidleniem.
- **`runtime/z/sys.zsharp`**: `System.os/architecture/version/dirname/cpuCount/monotonic/stdinRead/bytes/fromBytes`, środowisko i argumenty (`System.args/env/environ/setEnv/unsetEnv` — stan w `zs_sget`, źródło `/proc/self/environ`
  i `/proc/self/cmdline`, obsługa `ZS_ARG0` jak w `zs_init`, kolejność i semantyka `setenv/unsetenv` z glibc), `File.readBytes/writeBytes` (zapis częściowy do pierwszego błędnego elementu jak w C).
  `System.version` zwraca tę samą wartość co C (`0.0.1`) — **żadne wersje nie zostały zmienione**.
- **`runtime/z/num.zsharp`**: `intval` (int/float z nasyceniem/bool/null/tekst: `strtoll` dziesiętnie, potem `strtod` + obcięcie, zapis szesnastkowy całkowity) i `boolval`; `zs_trunc` (obcięcie double → int64 na samych bitach);
  `zs_f2i` używa `zs_trunc` zamiast `intval` (unikamy rekurencji, gdy `intval` jest w Z#).
- **Niezależność od C wewnątrz runtime'u Z#**: `System.bytes(...)` w `builtins/num/ucd/sys.zsharp` zastąpione `zsm_System_bytes(...)` (linker przepisuje tylko wywołania w programie użytkownika, nie w doklejanym runtime'ie, więc te wywołania nadal szły do C);
  `zs_x86()` używa `zsm_System_architecture()` (własna sonda `getpid`, bez libc).
- **`lib/prelude.zsharp`**: `ported()` +`intval`,`boolval`; `portedModules()` +19 funkcji modułów; `zFiles()` +`proc.zsharp`. **`lib/embedded.zsharp`** zregenerowany.
- **Przywrócone nagłówki**: w archiwum plikom `runtime/{builtins,errno,num,sys,ucd,ucd_data}.zsharp` i `runtime/native/zs_unicode.inc` brakowało początkowych linii komentarzy, które są we wkompilowanym `embedded.zsharp`
  — nagłówki przywrócono z `embedded.zsharp` (replika generatora odtwarza oryginalny `embedded.zsharp` bajt w bajt).
- **Testy/CI**: `tests/rt_proc_parity.zsharp` + `.out` (System/File bajty/`intval`/`boolval`/środowisko/`Process`), zadanie `rt-parity` w `.github/workflows/check.yml` uruchamia go w obu trybach (`zsc`, `zzc`).
- **Inwentarz**: `runtime/PORT.md` — 20 pozycji `c` → `both` (`b_intval`, `b_boolval`, 14× `System`, 2× `File`, 2× `Process`).
- **Weryfikacja** (brak toolchaina Z# w środowisku): napisano interpreter podzbioru Z# w Pythonie (`Raw` → ctypes i prawdziwe syscalle) i uruchomiono nim kod Z# na prawdziwym `zs_rt.c` (gcc, `libzsrt.so`) jako wyroczni.
  Porównano ok. 4,2 tys. wyników, **0 różnic**: `intval` (ok. 370 napisów m.in. granice int64, hex, inf/nan, NUL, białe znaki, floaty), `boolval`, `System.*` (dirname, bytes, 400× fromBytes z niepoprawnym UTF-8, args/env/environ po `setEnv/unsetEnv`),
  `File.readBytes/writeBytes` (do 70 kB), `Process.exec/run` (45 przypadków: kody wyjścia, sygnał, 70 kB na stderr, brak polecenia, EACCES, skrypt bez `#!`, `PATH`, środowisko potomka), `stdinRead`;
  dodatkowo regresja 2671 porównań dla wcześniej przepisanych wbudowanych oraz `tests/rt_parity`, `rt_ucd_parity`, `rt_sys_parity` w trybie Z#.
- **Uwaga**: jak w poprzednich sesjach kod Z# nie był uruchomiony przez prawdziwy `zsc/zzc` (brak ziarna) — pierwszy przebieg CI jest właściwą weryfikacją; `.out` nowego testu wyprowadzono z interpretera (tryb Z# = tryb C na linijkach bez `try`).

## Runtime w Z# — fazy 1–2: moduł `Raw`, warstwa na syscallach, kolejne wbudowane (wersje komponentów bez zmian)
- **Moduł `Raw`** (`runtime/native/zs_rt.c`, `zs_native.h`, `IrTables.MODULES`, delegacja w `lib/interp_rt.zsharp`): surowa pamięć i `Raw.syscall` (instrukcja systemowa bez libc na x86-64/aarch64). Test `tests/raw/raw_basic.zsharp`
  (katalog `raw` dodany do `tests/run_conformance.zsharp`, tylko zsc/zzc). Dodatkowo C zweryfikowano harnessem gcc (także ASan/UBSan).
- **`runtime/z/`** (nowe): `errno.zsharp`, `builtins.zsharp` (`has_key`, `trim`, `index_of`, `replace`, `split`, `chars` — status `both`), `sys.zsharp` (`System.pid/cwd/chdir/nowNanos/time/hostname`,
  `File.read/write/append/exists/delete/rename/chmod/symlink/readlink/realpath/stat`, `Directory.exists/create/remove/list` na `Raw.syscall` — status `both`).
- **Linker**: `module_pass` (`lib/link.zsharp`) podmienia przy `ZS_RT=z` wywołania modułów na `zsm_*`; `lib/prelude.zsharp`: `portedModules()`, `zSource()`, `ZS_RT_Z=KATALOG`; tryb domyślny bez zmian.
- **Inwentarz**: `runtime/PORT.md` 177 funkcji (48 `both`, nowy obszar `raw`); `scripts/runtime_status.zsharp` rozpoznaje `PORT.toml` i `PORT.md` oraz raportuje wewnętrzne API poza inwentarzem.
- **Generator embedded** (`scripts/gen-embedded-rt.zsharp`) dołącza `runtime/z/*.zsharp`; `lib/embedded.zsharp` zregenerowane (zgodność sprawdzona bajt w bajt portem generatora).
- **Testy/CI**: `tests/rt_parity.zsharp` (+5 linii), `tests/rt_sys_parity.zsharp`, `.github/workflows/check.yml` (parytet System/File/Directory w zsc i zzc).
- **Faza 3 (Unicode i liczby)**: `runtime/z/ucd.zsharp` + `ucd_data.zsharp` (tablice UCD jako dane; generator `scripts/gen-ucd-z.zsharp`), `runtime/z/num.zsharp` (`Math.floor/ceil/round/abs/min/max/sqrt`, `strval(float)`, `floatval(tekst)` na liczbach dużej precyzji),
  `runtime/z/builtins.zsharp` rozszerzone o `upper`, `lower`, `join`, `sort`, `push`, `ord`, `chr`. Inwentarz: 71 z 177 w stanie `both`. Testy: `tests/rt_ucd_parity`, `tests/rt_num_parity`, rozszerzony `tests/rt_parity`.
- **Poprawka istniejącego błędu**: `tests/rt_parity.out` oczekiwało `wółż` dla `reverse("żółw")`; runtime C zwraca (poprawnie) `włóż`.
- **Weryfikacja**: wszystkie pliki `runtime/z/*.zsharp` uruchomiono interpreterem podzbioru Z# (Python) na prawdziwym runtime'ie C (ctypes) i porównano wyniki: m.in. ~105 tys. porównań Ucd (wszystkie krańce tablic), ~1,1 tys. float→tekst, ~1,2 tys. tekst→float, ~7,5 tys. Math, ~20 tys. wbudowanych tekstowych, ~2 tys. join/sort/push/ord/chr, 57 operacji na plikach. Mutacja kodu jest wykrywana.
- **Uwaga**: brak toolchaina Z# w środowisku (archiwa nie zawierają ziarna ani binarek) — kod Z# zweryfikowano statycznie (balans składni), logikę syscalli modelem w Pythonie na prawdziwych wywołaniach jądra,
  a C harnessem gcc; pliki `.out` wyprowadzono ręcznie. Pierwsze uruchomienie `rt-parity` w CI jest właściwym testem.

## Zmiana składni atrybutów: `@when(...)` zamiast `#[when(...)]`
- Komentarze w Z# są zawsze `#` (jednoliniowe), `##` (dokumentacyjne) i `#( )#` (wieloliniowe) — `#[...]` nie ma już żadnego znaczenia.
- Atrybut kompilacji warunkowej to osobna składnia: `@when(WARUNEK)` w linii tuż przed elementem. Lekser zna teraz znak `@` (`OPS1`),
  a atrybuty są konsumowane przed parserem (`features.applyWith`, `features.stripAttrs`), więc parser ich nie widzi.
- Edycja ma teraz realne znaczenie składniowe: w `0.1` użycie `@when` to błąd z podpowiedzią („wymaga edycji 0.2”), w `0.2` składnia jest dozwolona.
- zlint: Z060 (błędny `@when`, także zły kształt atrybutu) i Z061 (nieznany atrybut); lint parsuje źródło po `stripAttrs`.
- Testy `tests/features_test.zsharp` przepisane (41 asercji, `.out` odtworzony). Wersje komponentów bez zmian.

## Sesja „edycje, cechy, .build, Std.Sh POSIX, plan runtime'u w Z#”
- **Numeracja wersji** (`docs/VERSIONING.md`): Z# / zsi / zzc = 0.2.0, zsc / zst = 0.1.0, Z# Tools (zfmt, zlint, ztest, zls, zdoc) = 0.0.1.
  Napisy `--version`, `Z#.toml`, wrapper `z#` (0.2.0) i workflowy ujednolicone. Wersje zsi i zzc w `--version` zmieniono z 0.3.0 na 0.2.0 (świadoma decyzja).
- **Edycje** (`lib/edition.zsharp`, `docs/EDITIONS.md`): `[package].edition = "0.2"`, wersje a nie daty; brak klucza = `0.1`; walidacja formatu/znanych/nowszych.
- **Cechy** (`[features]` w manifeście, `manifest.resolve_features`, `lib/features.zsharp`, `docs/FEATURES.md`): `default`, zależności przechodnie, wykrywanie cykli,
  `--features/-F`, `--no-default-features`, `--all-features`; kompilacja warunkowa `@when(...)` (klucze feature/flag/os/arch/profile/backend/edition; `not/all/any`),
  włączana od edycji 0.2. Hook `features.load/apply` w `zsi`, `zsc`, `zzc` i linkerze modułów (`lib/link.zsharp`); cache `zsi --native` uwzględnia konfigurację.
- **Skrypt `.build`** (`lib/buildscript.zsharp`, `docs/BUILD.md`): dyrektywy `z#:feature/flag/env/module/link-lib/link-search/link-arg/rerun-if-changed/rerun-if-env-changed/warning/error`,
  cache wyniku, `ZS_EXTRA_MEMBERS` (człony `Workspace.*` z generowanych plików).
- **Wrapper `z#` 0.2.0**: polecenia `features`, `edition`, `prebuild`; flagi cech przy `build/run/check/test`; `new/init --build`; scaffold z `edition` i `[features]`; `doctor` pokazuje edycję.
- **zlint**: reguły Z060 (błędny `@when`) i Z061 (nieznany atrybut).
- **Std.Sh**: ~85 nowych funkcji POSIX bez wywoływania poleceń (zob. `docs/STDLIB.md`); `touch`/`cat` rozszerzone zgodnie wstecznie; naprawiony `isLink` (runtime zwraca `kind = "link"`).
  Wkompilowane źródła Std (`lib/embedded.zsharp`) zregenerowane.
- **Runtime w Z#**: `docs/RUNTIME.md` (etapy 0.2–0.5), inwentarz `runtime/PORT.toml` (157 funkcji), `scripts/runtime_status.zsharp` (`--check`, `--write`).
- **CI**: `.github/workflows/build.yml` (Z-Sharp: `zzc wrapper/src/main.zsharp`; Z-Sharp-Tools: macierz 5 narzędzi), `check.yml` poprawiony (generator embedded to teraz `zsi scripts/gen-embedded-rt.zsharp --check`).
- **Testy**: `tests/features_test.zsharp` (39 asercji), `tests/std/sh_posix.zsharp`.
- **Runtime w Z# — faza 1 (start)**: 18 wbudowanych (`in_array`, `keys`, `values`, `range`, `reverse`, `to_hex`, `is_digit/alpha/alnum/space/hex_digit`, `repeat`, `array_slice`, `pad_left/right`, `contains`, `starts_with`, `ends_with`) ma wersję w Z# (`lib/prelude.zsharp`), włączaną `ZS_RT=z`; domyślnie nadal C. Linker domyka zależności prelude (`prelude_pass`). Test parytetu `tests/rt_parity.zsharp`, zadanie CI `rt-parity`, inwentarz: 21 pozycji `both`. Wersje komponentów bez zmian.
- **Uwaga**: zmiany napisano bez dostępu do toolchaina Z# (nie ma w środowisku stage0/zsi) — zweryfikowano statycznie (balans składni, nazwy funkcji, symulacja algorytmu zakresów, YAML) i testy `.out` wyprowadzono ręcznie; pierwszy przebieg CI jest właściwą weryfikacją.

## Sesja „skrypty w Z#, poprawki interpretera”
- **Skrypty przepisane na Z#** (miały rozszerzenie `.zsharp`, ale zawierały bash/Python): `tests/run_conformance.zsharp` (dawny `.sh`),
  `scripts/gen-embedded-rt.zsharp` i `scripts/gen-unicode-tables.zsharp` (dawne `.py`), `zsi-main/tests/run.zsharp`, `zzc-main/tests/run.zsharp`.
  Uruchamiane przez `zsi`. Generatory dają wynik bajt w bajt zgodny z wersjami Pythona (tablice Unicode czytane z plików UCD 15.0:
  `--ucd KATALOG`). `run_conformance.zsharp` w trybie `zsi` pomija `std/regex` (znane ograniczenie ZAMM w interpreterze).
- **Interpreter (`lib/interp_rt.zsharp`)**: dodano `Ucd.*` i `Socket.readBytes/writeBytes/tlsConnect`; `Task`/`Channel` zgłaszają czytelny
  błąd, a każda nieobsłużona funkcja modułu — wyjątek zamiast cichego `null`.
- **Runtime (`zs_rt.c`, `m_System_resolveImport`)**: `import Workspace.*` działa także przy ścieżce względnej skryptu (np. `cd tests && zsi x.zsharp`).
- **Testy**: `tests/std/toml.out` miał o jedną pustą linię końcową za mało.

## Sesja „współbieżność, Unicode, TLS, LLVM 21” (0.2.0)
- **Współbieżność kooperacyjna** (`docs/CONCURRENCY.md`): moduły `Task` (`spawn/await/yield/sleep/id/done/count/cancel`) i `Channel`
  (`make/send/recv/tryRecv/close/len/isClosed`), zadania na własnych stosach C (`ucontext`) i własnych stosach aren ZAMM (wspólna arena
  poziomu 0), planista z `poll` dla gniazd i timerów, wykrywanie zakleszczeń. `await` = `Task.await` w programach używających `Task`.
  `Task.await` jako nazwa metody (parser akceptuje słowo kluczowe `await` po `.`). Tylko `zsc`/`zzc`. `Net.serveConcurrent` — serwer HTTP
  z zadaniem na połączenie. Testy: `tests/conc/*`.
- **Unicode**: wbudowane `upper/lower` obsługują UTF-8 (proste odwzorowania 1:1 z UCD 15.0: `żółć` → `ŻÓŁĆ`), `ord` zwraca punkt kodowy
  (spójnie z `chr`). Nowy moduł `Ucd` (tablice generowane przez `scripts/gen-unicode-tables.py` z `unicodedata`) i **`Std.Uni`**:
  NFC/NFD (z hangulem), `fold`, kategorie ogólne, klasy łączące, collation z dostrojeniem `"pl"` (a < ą < b …). Cele `zst` zachowują
  semantykę ASCII/bajtową. Test: `tests/uni/unicode.zsharp`.
- **Sieć**: klient **TLS** (`Socket.tlsConnect`, `Net.connectTls`, `https://` w `Net.request`; `libssl` przez `dlopen`, weryfikacja łańcucha i
  nazwy hosta; bez curl), bajtowe `Socket.readBytes/writeBytes`, `Net.readBytes/writeBytes/readAllBytes`, opcja `"binary" => true`
  (ciało odpowiedzi jako tablica bajtów, także `chunked`). Serwer nadal bez TLS.
- **Std.Gzip**: kompresja z **dynamicznym Huffmanem** (kody ≤ 15 bitów) — z trzech bloków (dynamiczny/stały/stored) wybierany najmniejszy;
  zgodne z zlib. Test: `tests/std/gzip_dynamic.zsharp`.
- **Naprawy**: lekser doklejał literały znak po znaku (kwadratowe zużycie pamięci, literał > ~85 kB wywoływał OOM); zmienne lokalne
  domknięcia przeciekały jako „wolne” i dawały `niezdefiniowana zmienna` przy tworzeniu domknięcia (np. `for ($i…)` w `function(){}`) —
  zmienna, której pierwsze wystąpienie jest zapisem, jest teraz lokalna; obejście błędu `zzc` przy `$obj->prop[$k][] = …` w `visibility`.
- **zst**: usunięto cel `c` (Z# → C robi `zzc --emit-c`); seed `c` w bootstrapie jest odświeżany przez `zzc`.
- **Bootstrap/narzędzia**: `SEED=zzc` (stage0 budowany istniejącym `zzc`, gdy ziarno jest nieaktualne), `scripts/gen-embedded-rt.py`
  (odtwarza `lib/embedded.zsharp` z `stdlib/` i runtime; literały dzielone na odcinki), `tests/run_conformance.sh`, macierz CI
  (`.github/workflows/ci.yml`: Linux x86-64/aarch64, LLVM 21/22, macOS, WSL — **niezweryfikowane w tej sesji**).
- **Weryfikacja**: LLVM 21.1.8 (conda-forge), bootstrap stage1–4 z punktem stałym (IR identyczny, binarki stage2 = stage3 = stage4),
  testy zgodności `zsc`/`zzc` (`conformance`, `m3`, `std`, `conc`, `uni`), `zsi`, `zst-js`, `zst-cpp`.
- **Std.Test / ztest**: `Test.snapshot($nazwa, $wartość, $katalog = ".snapshots")` (testy migawkowe); `ztest --update` ustawia `ZTEST_UPDATE=1`, więc odświeża też migawki. Test: `tests/std/test_snapshot.zsharp`.
- **Aktualizacja strony** (`website/`): nowe kamienie milowe, pełna lista modułów `Std.*`, przykłady `Task`/Unicode/HTTPS, dokument CONCURRENCY.

## Sesja „interpreter zsi, widoczność, gzip, Unicode, watch”
- **Rozszerzenie plików**: Z# używa wyłącznie `.zsharp` (wszędzie: kompilatory, testy, dokumentacja). **zpm usunięty**.
- **Widoczność** (`lib/visibility.zsharp`, błędy **E0150** private / **E0151** protected): egzekwowana w linkerze (zsc, zzc, zst, zsi). Parser zapisuje modyfikator jako dodatkowy ostatni element węzłów Prop/Method (tylko gdy nie-public). Dla `$obj->x` o nieznanym typie błąd tylko wtedy, gdy WSZYSTKIE deklaracje nazwy są niedostępne (zachowawczo). Stałe klas nie mają jeszcze widoczności. `zlint` Z001/Z002 uzupełnia sprawdzanie. Testy: `tests/errors/*`, `tests/conformance/visibility`, `scripts/run-errors.sh`.
- **zsi 0.3.0 — prawdziwy interpreter**: `lib/interp.zsharp` (tree-walk po IR; bez zsc i bez kompilatora) + `lib/interp_rt.zsharp` (GENEROWANY przez `scripts/gen-interp-rt.py` z tabel `lib/ir.zsharp`; `--check` w CI). `zsi plik.zsharp` = interpreter; `zsi --jit` = ORC JIT (LLVM) przez `zsc jit`, tryb ścisły (kod 3 bez LLVM-C API; `ZSI_JIT_FALLBACK=1` wraca do AOT); `--native` = dawny AOT z cache. `extern` tylko w `--jit/--native`. `scripts/build-zsllvm.sh` buduje `libzsllvm`.
- **Runtime**: `System.stdinRead` także w zst (js/php/rust/cpp); `File.readBytes/writeBytes`; `zs_obj_peek` (odczyt bez dup, mniej kopii COW).
- **Std.Gzip** (`stdlib/gzip.zsharp`): deflate (LZ77 + stałe Huffmana), inflate (stored/fixed/dynamic), gzip, zlib, pliki; dane binarne jako tablice bajtów.
- **Std.Unicode** (`stdlib/unicode.zsharp`): punkty kodowe UTF-8, upper/lower/title/fold (łacina, greka, cyrylica, ormiański, pełna szerokość), kategorie, szerokość kolumn terminala, padLeft/padRight. Bez NFC/NFD.
- **Tryb watch**: `Sh.snapshot/changed/watch` (polling mtime+rozmiar), `ztest --watch [--interval MS] [--max-runs N]`.
- Nowe repozytoria narzędzi: zfmt, zlint, ztest, zdoc, zls.

## Sesja „runtime wlinkowany w binarkę narzędzia”

- Naprawa: `zzc: nie znaleziono Z-Sharp/runtime/native/zs_rt.c — ustaw ZS_HOME`. Przyczyna: `zs_root` zwracał `$ZS_HOME` (lub katalog z `Workspace`) bez sprawdzenia, czy leży w nim runtime, i nigdy nie sięgał po kopię wkompilowaną w binarkę.
- `lib/rtroot.zsharp`: nowe `valid`, `materialize`, `resolve_ex`, `resolve`. Kolejność: `ZS_HOME` (walidowany) → `share/z-sharp` → kopia wkompilowana → `Workspace`. Zapis kopii: cache użytkownika, a przy błędzie `$TMPDIR` (`/tmp`).
- zzc 0.3.0 (`--doctor`, `--keep-c`, `--clean-cache`), zsc i zst używają wspólnego `rtroot.resolve`.

## Sesja „samowystarczalne kompilatory, import plikowy”
- **Std w binarkach**: `scripts/gen-embedded.sh` generuje `lib/embedded.zsharp` (stdlib + źródła runtime); linker używa wkompilowanego `Std.*`, gdy brak plików na dysku (ZS_STD / ZS_HOME/stdlib wciąż mają pierwszeństwo). `lib/rtroot.zsharp` zapisuje wkompilowany runtime do cache — zzc, zsc i zst działają bez Z-Sharp w systemie i bez ZS_HOME. zst: `scripts/gen-embedded.sh` → `src/embedded_zst.zsharp` (runtime js/php/rs/hlpp). Aktualność generowanych plików sprawdza `.github/workflows/check.yml`.
- **import plikowy**: `import plik/modul;`, `./x`, `../x`, `"plik/modul"` — ścieżka względem katalogu importującego pliku, odróżniona od `import Workspace.x;` (manifest) i `Std.x`. Parser Z# i Rust, `lib/imports.zsharp` (linker, zbc), interpreter stage0; test `tests/m3/fileimport`. Interpreter: ten sam plik importowany różnymi ścieżkami ładuje się raz.

## Sesja „LLVM-C API przez extern”
- **runtime/llvm/zsllvm.c** + **scripts/build-zsllvm.sh**: most do LLVM-C (nagłówki llvm-c 21): emisja obj/asm/bc (`LLVMRunPasses`, `LLVMTargetMachineEmitToFile`) i ORC LLJIT.
- **runtime/native/zs_rt.c**: forwardery `zs_llvm_*` (dlopen mostu; brak LLVM nie psuje runtime). Linkowanie z `-ldl` (zzc, zsc, zst c).
- **zsc**: nowy `src/llvmapi.zsharp` (`extern "c"`), backend LLVM-C API z automatycznym fallbackiem na opt/llc/clang (`--llvm-api`, `--no-llvm-api`, `ZS_LLVM_API`, `--llvm-shim`), polecenie `zsc jit` (ORC w procesie), `zsc toolchain` pokazuje aktywny backend.
- **zsi 0.2.0**: `--orc` / `--jit` / `ZSI_ORC=1` — JIT w procesie przez `zsc jit`; bez API wraca do kompilacji z cache.
- **docs/LLVM_API.md**. Zweryfikowane na LLVM 18 (nie 21).

## Sesja „extern w backendzie C, naprawa strony”
- **lib/ir**: `lower_ex($ast, true)` akceptuje `extern "lib" { func f(int $a, string $s): int; }` (typy `int/bool/float/string`, wynik także `void`, parametr `...$x` = variadic); `lower($ast)` jak dotąd odrzuca `extern`. Wynik IR zawiera `externs`, `extern_order`, `libs`. Funkcja `extern` przesłania wbudowaną o tej samej nazwie.
- **lib/emit_c**: wywołania `extern` → wrappery `zx_i/zx_f/zx_s` + prototypy z etykietami `__asm__` (bez kolizji z nagłówkami libc); semantyka jak w stage0 (`int` = `int64_t`, `string` = `const char *`, `null` ↔ `NULL`).
- **lib/emit_llvm** + **runtime** (`zs_x_i/f/s/rs` w `zs_rt.c`, `zs_native.h`): `extern` także w backendzie LLVM (zsc, zsi). **zsc**: `ir.lower_ex`, `-l<lib>` przy linkowaniu. **zsi** korzysta z tego przez zsc.
- **zst**: `extern` w celach c (przez emit_c), cpp i rust (`flat.zsharp`; rust: `#[link(name=..)] extern "C"`); cele js/php odrzucają `extern` jawnym błędem (brak dostępu do libc); poprawione wyszukiwanie `zs_runtime.hlpp` (cel cpp).
- **tests/run_conformance.sh** (brakował; wołają go testy narzędzi): 12 programów × zsc, zzc, stage0, zst-{c,cpp,rust,js} — 0 błędów.
- **lib/link**: moduły mogą zawierać `extern`; nowy pass `lib/syntaxlit.zsharp`.
- **lib/syntaxlit** (nowy): `await $x` → `$x`; `using R as $v { }` → `try/finally` z `close()` (jeśli klasa je definiuje); zagnieżdżone `func` podnoszone na najwyższy poziom.
- **zzc 0.2.0**: używa `lower_ex`, dokłada `-l<lib>` dla `extern "lib"`; testy `extern libc` i `using/await/func zagnieżdżone`. `zenitd` kompiluje się natywnie.
- **stage0/Cargo.toml**: zależność `zs-runtime` (nazwa pakietu), `cargo build` znów działa.
- **strona**: dodane `website/scripts/build.mjs` i `test.mjs` (brakowały), `dist/app.js` + `dist/app.css` (IIFE, działa z `file://`, dokumenty wbudowane), poprawiony workflow `build-docs.yml`.

## Sesja „niezależność od stage0”
- **bootstrap**: `bootstrap/bootstrap.sh` — stage0 (ziarno `c|ll|js|php`) → stage1..stage4, identyczny LLVM IR i binarki, narzędzia natywne, test zgodności. Rust niepotrzebny.
- **zsc**: wyłącznie backend LLVM >= 21 (`opt`→`llc`→linker), moduł `llvmtool`, wykrywanie/wymuszanie wersji, cache obiektu runtime, emisje `exe/obj/asm/bc/ll/ir/zbc`, `-O*`, `--target`; usunięta ścieżka C.
- **lib/emit_llvm**: błąd — tekstowa podmiana znacznika `STRCOUNT` psuła literały napisów (np. w `zsc`); GEP po typie elementu.
- **lib/ir, emit_llvm, emit_c**: `new Exception/Error` jako wyrażenie; odczyt niezdefiniowanej zmiennej → błąd wykonania (`zl_undef_var`); argumenty `echo` obliczane przed wypisaniem.
- **runtime**: `ZS_ARG0` (launcher podaje `args()[0]`), `zl_undef_var`.
- **zst**: pełne cele js, php (IR, nie składniowo), c, **cpp**, **rust** (wspólny emiter spłaszczający `flat.zsharp`), runtimes `zs_runtime.{js,php,rs,hpp}`, bundle, `--run`, `--check`.
- **zzc**: linker modułów (klasy, domknięcia, importy), cache obiektu runtime, `run`, `--dry-run`.
- **zsi**: uruchamianie bez stage0 (natywnie + cache), `--legacy` dla stage0.
- **testy**: `tests/conformance`, `tests/run_conformance.sh`, `tests/run.sh` w każdym narzędziu.

## Poprawki budowy stage0
- `stage0/Cargo.toml`: zależność `runtime` wskazywała pakiet o nazwie `zs-runtime` — dodano `package = "zs-runtime"` (inaczej `cargo build` kończy się błędem „no matching package found”).
- `stage0/zs-parser/src/ast.rs`, `dump.rs`: dodano brakujący wariant `ExprKind::Spread` używany przez parser, interpreter i VM (inaczej błąd E0599 / E0004).

# Zmiany (wersja pozostaje 0.0.1)

## Sesja „zenitd jako poligon: extern w stage0"
- **stage0**: wywołania `extern "c"` w interpreterze (`zs-interp/src/ffi.rs`): dlsym + do 6 argumentów całkowitych; `string` ↔ `char *` (null ↔ NULL). `zsc0 run`, `exec` i bundle uruchamiają teraz kod z libc (dotąd: błąd „linkowanie extern tylko w zsc").
- **stage0**: `zsc0 bundle <pakiet.zbc> -o <wyjście>` — brakowało go w `main.rs`, mimo że `scripts/fixpoint.zsharp` go wołał (etap „standalone zsc" kończył się błędem).
- **stage0**: wątek główny blokuje sygnały, więc `SIGCHLD` skierowany do procesu trafia do `signalfd` w wątku interpretera (wcześniej ginął; demony na `signalfd` widziały zakończenie dzieci dopiero po przeterminowaniu pollingu).
- **stage0**: bundle jako PID 1 — przed zamontowaniem `/proc` `current_exe` zawodzi, więc ładunek jest szukany przez `argv[0]`; wątek interpretera próbuje coraz mniejszych stosów (1 GiB → 4 MiB), gdy rezerwacja się nie udaje (VM z małą pamięcią).
- Test złoty `tests/m3/extern.zsharp`.

## Sesja „rozbudowa stdlib"
- Nowe moduły `Std.*` (czysty Z#, identyczne w interpreterze i w kodzie natywnym C): **Base64** (+hex), **Hash** (SHA-256/SHA-1/MD5/HMAC/CRC-32/Adler-32/FNV-1a),
  **Csv** (RFC 4180), **Random** (`Rng`, xorshift128, `uuid4`), **Text** (`format` z interpolacją `{klucz}`, `slug`, `wrap`, `levenshtein`, …). Opis: `docs/STDLIB.md`.
- Testy złote `tests/std/{base64,hash,csv,random,text}` (skróty zweryfikowane względem Pythona); zarejestrowane w `stage0/zs-interp/src/stdlib.rs`.
- Naprawiony nieaktualny test `tests/std/net_client` (oczekiwał braku HTTPS; od czasu transportu przez `curl` sprawdza tylko prefiks błędu).
- `run_all`: 27 grup OK w interpreterze; `--native`: nowe moduły OK, `tests/zamm_test.zsharp [natywny C]` nadal nie przechodzi (znany brak klas w tym teście).
- Uwaga środowiskowa: `Cargo.lock` w wersji 4 wymaga cargo ≥ 1.78; z cargo 1.75 usuń plik i zbuduj ponownie.

## Sesja „ZAMM i M6"
- **M4 / ZAMM**: konserwatywny GC usunięty; runtime natywny używa aren per ramka (`zs_enter`/`zs_leave`), promocji ucieczek (return, bariera zapisu, statyki, wyjątki), regionów pętli z analizą żywotności (`lib/regions.zsharp`). Opis: `docs/MEMORY.md`. Testy: `tests/m4/zamm`, `tests/m4/gc_stress`. stage3 nadal daje identyczny C.
- **M6**: VM bajtkodowa w stage0 (`vm.rs`, test różnicowy `tests/m6/vm`), `zsi --jit` z cache i fallbackiem. Opis: `docs/VM.md`.
- **M3 (luki)**: wyrażenie `match` w backendzie natywnym (`lib/matchlit.zsharp`); wywołania funkcji wariadycznych z pominiętymi parametrami domyślnymi; `??` na zagnieżdżonych brakujących kluczach w runtime natywnym.

## Sesja „M3/M4/M5 domknięte, strona WWW"
- **M4 (etap pośredni, zastąpiony ZAMM)**: konserwatywny GC mark-and-sweep w `runtime/native/zs_rt.c` (klasy rozmiarów, chunki 64 KiB, wskaźniki wewnętrzne, korzenie: stos/rejestry/.data+.bss),
  `System.gc()`, `System.gcStats()`, zmienne `ZS_GC*`, tryb `ZS_GC_STRESS`. Opis i odstępstwo od SPEC: `docs/MEMORY.md`. Test: `tests/m4/gc_stress`. stage3 nadal daje identyczny C.
- **M3**: spread w literałach tablic `[...$a]` (Rust: `ExprKind::Spread`; Z#: parser, sema, nowy `lib/spreadlit.zsharp` w potoku po `link`). Test: `tests/m3/spread`.
- **M5**: strefy czasowe w `Std.Time` (`inZone`, `makeInZone`, `addInZone`, `zoneInfo`, `%Z`), regex: lookbehind, `\p{..}`/`\P{..}`, flaga `u`; HTTPS w `Std.Net` przez `curl`.
  Testy: `tests/std/time_zones`, `tests/std/regex_unicode`.
- stage0: stdlib i prymitywy systemowe w `zs-interp/src/{stdlib,sys}.rs`, `System.gc/gcStats` (atrapy).
- Strona `website/` (TypeScript + esbuild, testy `node:test`), `index.html` w korzeniu, workflow `build-docs.yml` (GitHub Pages), `check.yml` (CI).
- Znane braki: domknięcia w zst js, natywny TLS, pełne tablice Unicode, `Socket` w `builtin_modules()` linkera (Std.Net natywnie nietestowany).

## Sesja „M3 domknięty, M5 stdlib, skrypty w Z#"
- **M3 (domknięcia i nie tylko) w backendach natywnych**: `lib/closures.zsharp` (lifting domknięć z przechwyceniem przez wartość, funkcje strzałkowe,
  wywołania wartości `$f(...)`, `zs_call`/`zs_spread`), argumenty nazwane i spread także dla metod (`zs_invoke_n`), pola statyczne (`zs_sget/zs_sset`),
  funkcje wyższego rzędu `map/filter/reduce/each/find/any/all/sum/usort` (`lib/prelude.zsharp` w Z# dla C/LLVM; wbudowane w stage0). Testy: `tests/m3/`.
- **M5 — biblioteka standardowa** (`stdlib/`, `docs/STDLIB.md`): `Std.Json`, `Std.Toml`, `Std.Regex`, `Std.Time`, `Std.Path`, `Std.Os`, `Std.Net`
  (TCP/UDP/DNS, URL, klient i serwer HTTP/1.1; bez TLS). Działają identycznie w interpreterze, C i LLVM. Testy: `tests/std/`.
- Nowe prymitywy w stage0 i runtime C: `System.{setEnv,unsetEnv,environ,cwd,chdir,pid,hostname,nowNanos,monotonic,sleep,localOffset,bytes,fromBytes}`,
  `File.{stat,rename,realpath,chmod,symlink,readlink}`, `Directory.remove`, moduł `Socket`. Deklaracje LLVM generowane z `IrTables.MODULES`.
- stage0: `zsc0 bundle`, import `Std.X` (stdlib wkompilowana + cache), poprawiony alias runtime w `stage0/Cargo.toml`.
- **Skrypty w Z# (shebang `#!/usr/bin/env zsi`)**: `scripts/{bootstrap,core_status,fixpoint,stage3,lib}.zsharp` zastępują `.sh`;
  `scripts/tests/{lexer_parity,parser_parity,run_all}.zsharp` — prawdziwy Z# (poprzednio bash/pusty plik). Wspólna biblioteka: `import Workspace.Scripts;`.
- `scripts/Linux-Distributions/{install,remove}.sh`: instalacja/usuwanie `zsi zzc zsc zst` na dowolnej dystrybucji; wersja z `Z#.toml` narzędzia,
  binarka z `releases/download/<wersja>/<narzędzie>`; `--immutable` (także `--immuntable`) → `$HOME/.local/bin`.
- Workflowy `build.yml` w zsc/zsi/zst/zzc: instalator Z# + budowa ze źródeł + test dymny + artefakt/asset wydania. `zzc/Z#.toml` uzupełniony;
  zależności narzędzi wskazują `Zenit-Linux/Z-Sharp`.

## Sesja „klasy natywnie i stage3"
- `lib/classes.zsharp`: lowering klas do funkcji (obiekty jako uchwyty `ZS_OBJ` z tablicą pól; `new` → `Klasa__new`, metody → `Klasa__m($this,…)`, dyspozytor `zs_invoke`, `zs_isa`, stałe wstawiane, `parent.`/`Klasa.statyczna()` statycznie); klasy wyjątków (`extends Exception/Error`, catch → łańcuch `zs_isa`); zapis `$o->pole[...] = v` bez kopiowania tablicy (`zs_obj_take/put`).
- Wariadyczne `...$x` (pakowanie argumentów), `System.version`, `System.resolveImport` w runtime C.
- Runtime C: obiekty, rzucanie obiektów-wyjątków, komunikaty zgodne ze stage0; runtime JS w zst: obiekty.
- `throw` ustawia numer linii po ewaluacji wyrażenia (zgodnie z interpreterem).
- `scripts/stage3.sh` (w `bootstrap.sh`): natywna samokompilacja zsc, C identyczny dla interpretera/zsc2/zsc3/zsc4.
- `zsc/src/main.zsharp`: brakujący `import Workspace.emit_c`.

## Sesja „moduły i bity"
- `lib/link.zsharp`: natywny linker modułów Z# (funkcje + import + namespace; cykle i kod top-level w module → błąd `E0106`); używany przez `zsc` i `zst`.
- Operatory bitowe (`& | ^ << >> ~`) w runtime C (`zv_bit*`, `zv_shl/shr`, maskowanie przesunięć jak stage0), backendach C/LLVM i w `zst` js.
- Testy: `imports`, `bitops`, `bitops64` (natywne), `imports`/`bitops`/`mod_*` (zst).

## Sesja „niezależność"
- **Natywny runtime w C**: `runtime/include/zs_native.h` + `runtime/native/zs_rt.c` (wartości, tablice uporządkowane z haszem i COW, napisy UTF-8, wyjątki setjmp, ~60 wbudowanych, moduły Math/System/File/Directory/Process). Archiwum nie zawierało nagłówka, który emituje `emit_c` — odtworzony od zera; backend nie wymaga już `libzs_runtime.a`.
- **Backend LLVM**: `lib/emit_llvm.zsharp` (`zsc build --backend llvm`, `--emit ll`, `--target <triple>`); `z#`/`zsc`/`zzc` korzystają z tego samego runtime.
- `emit_c`: moduły `File/Directory/Process/System.*` (`m_<Moduł>_<fn>`), `catch (Error)` łapie tylko `Error`, poprawny zapis zagnieżdżonych tablic (write-back), `main(argc, argv)`, `push`/`dump` wieloargumentowe, `pad_*`/`array_slice` 2–3 arg., `utf8_lossy` w `substr` (jak stage0).
- **stage0**: `zsc0 bundle <pakiet.zbc> -o <wyjście>` — binarka standalone (runtime + ładunek). Naprawiony alias `zs-runtime` w `stage0/Cargo.toml` (archiwum się nie budowało).
- `scripts/{bootstrap,fixpoint,core_status,lib}.sh`, `tests/{run_all,lexer_parity,parser_parity}.sh` — brakowały w archiwum.
- **wrapper/**: źródło binarki `z#` (new/init/build/run/check/test/transpile/clean/doctor/stages), 34 testy.
- Testy różnicowe natywne: `zsc/tests/native` (C i LLVM vs interpreter).

- Rdzeń w Z#: **`lib/manifest.zsharp`** (parser `Z#.toml`: wartości, tabele, `[[tablice]]`, inline, klucze kropkowane, walidacja, `find_manifest`, raport) z parytetem względem `zsc0 manifest`; `[memory]` → `zamm.config_from`.
- Backend natywny: **tablice asocjacyjne** (klucze int/string, kolejność wstawiania, `keys/values/has_key`), **wyjątki** (`try/catch/finally`, `throw new Exception/Error`, `getMessage`, `break/continue/return` przez `finally`). Testy różnicowe: 16 programów.

- `print` → **`necho`** (echo bez nowej linii i bez separatora, wiele argumentów); `echo` z nową linią, `eecho` na stderr.

- `println` → **`echo`** wszędzie (interpreter, sema, narzędzia, testy, dokumentacja). `echo` dodaje spacje między argumentami i nową linię; `eprintln` → `eecho`; `print` bez zmian (bez nowej linii).
- ZAMM i runtime przepisane do Z# (`zamm/*.zsharp`, `runtime/main.zsharp`) z testami zgodności.
- Nowe: `lib/ir.zsharp`, `lib/emit_c.zsharp`, `runtime/include/zs_native.h`, `zs_array_set` w `libzs_runtime.a`.
- `zsc`: `build` (exe/c/ir/zbc), `run`, `check --strict/--native`, `analyze`, `stages`, kody wyjścia, diagnostyki `plik:linia: błąd [Exxxx]`.
- `zst`: `echo`/`eecho` transpilowane do pomocników PHP zachowujących semantykę Z#.
- Odtworzone brakujące elementy archiwum: korzeń `Cargo.toml`, `scripts/{bootstrap,fixpoint,core_status}.sh`, `tests/{run_all,lexer_parity,parser_parity}.sh`, `zamm/README.md`.
- Naprawione: alias zależności `zs-runtime` w `stage0/Cargo.toml`; `tests/sema_sample.zsharp` (nieparsowalny `echo(a, b)`); `tests/basics.zsharp`/`nomain` zgodne z `.out`.
