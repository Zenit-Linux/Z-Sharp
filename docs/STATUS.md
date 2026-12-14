# Status Z# 0.3.0 (po sesji „runtime 85%, kolekcje preludium, naprawy”)

Legenda: ✅ działa i jest testowane · 🟡 częściowo · ❌ brak. Platforma weryfikacji: Linux x86-64, LLVM 21.1.8.

## Wersje i nowe elementy (rozbudowa 0.2)

| Komponent | Wersja | | Element | Stan |
|---|---|---|---|---|
| Z# | 0.3.0 | | zsi / zzc | 0.2.0 | | edycje (`edition`) | 🟡 napisane, niezweryfikowane toolchainem (patrz CHANGELOG) |
| zsc / zst | 0.1.0 | | cechy + `@when` | 🟡 jw. |
| Z# Tools | 0.0.1 | | skrypt `.build` | 🟡 jw. |
| | | | `Std.Sh` POSIX | 🟡 jw.; test `tests/std/sh_posix` |
| | | | runtime w Z# (cel 0.5) | 🟡 fazy 1–2 (start): 71/177 pozycji `both` (Z# obok C, `ZS_RT=z`; System/File/Directory na `Raw.syscall`, Ucd i Math/strval/floatval bez libc/libm), 0 `z`; moduł `Raw` 🟡; plan: `docs/RUNTIME.md` |

## Narzędzia

| Komponent | Rola | Stan | Co działa | Znane ograniczenia | Weryfikacja |
|---|---|---|---|---|---|
| **zsc** | kompilator, **wyłącznie backend LLVM >= 21** | ✅ | `build/run/check/analyze/runtime/toolchain`, emisje `exe/obj/asm/bc/ll/ir/zbc`, `-O0..-Oz`, `--target`; brak ścieżki C; klasy, domknięcia, wyjątki, moduły | wbudowane spoza podzbioru natywnego → `E0103`; tylko x86-64/Linux sprawdzone | `zsc/tests/run.sh` (20 kontroli), `tests/run_conformance.sh zsc` |
| **zst** | transpilator | ✅ | cele **js, php, cpp, rust** (cel `c` usunięty — robi to `zzc --emit-c`) (pełny język przez linker modułów + IR), `php-src` (starszy, składniowy); `--run`, `--check`, bundle jednoplikowy | `Socket.*`, `Task.*`, `Ucd.*` tylko w `zsc`/`zzc`; js: int64 przez BigInt (wolniej powyżej 2^53); rust/cpp: wolna kompilacja dużych programów | `zst/tests/run.sh`, samohosting `zsc` przez każdy cel |
| **zzc** | frontend gcc (Z# → IR → C → gcc) | ✅ | pełny język (klasy, domknięcia, importy), cache obiektu runtime kluczowany flagami, `-O/-g/-flto/-S/-c/-fsanitize`, `run`, `--dry-run` | to sterownik gcc, nie wtyczka `cc1`; jeden plik wejściowy (reszta przez `import`) | `zzc/tests/run.sh` |
| **zsi** | uruchamianie | ✅ | **bez stage0**: kompilacja natywna przez `zsc` + trwały cache (ciepłe uruchomienie ≈ 6 ms), `-e`, `--check`, `--compile`, `--emit-zbc`, `args[0]` jak w interpreterze | brak własnej VM; wykonanie `.zbc` tylko przez `--legacy` (stage0) | `zsi/tests/run.sh` |
| runtime natywny (C) | wspólny dla zsc/zzc | ✅ | patrz `docs/SPEC.md` § „Zachowanie runtime natywnego”; **zadania kooperacyjne `Task`/`Channel`** (`docs/CONCURRENCY.md`), **TLS klienta** (libssl przez dlopen), bajtowe sockety, **Unicode** (UCD 15.0: `upper/lower/ord`, NFC/NFD) | brak wątków systemowych i wywłaszczania; wartości między zadaniami jako trwałe kopie | `tests/conc`, `tests/uni`, `tests/std` |
| runtimes zst | `zs_runtime.{js,php,rs,hpp}` | ✅ | pełny zestaw wbudowanych i modułów `Math/System/File/Directory/Process` | `Socket.*`, `Task.*`, `Ucd.*` → błąd; `upper/lower/ord` ASCII/bajtowe | testy zgodności |
| stage0 (Rust) | **ziarno legacy** | 🟡 | nadal buduje się i działa | niepotrzebny do bootstrapu | `SEED=rust` |
| **z#** (wrapper) | jedno polecenie | ✅ | buduje się natywnie kompilatorem stage4 | nie zmieniany w tej sesji | — |

## Bootstrap

Zobacz `docs/BOOTSTRAP.md`. Skrót: ziarno (`c|ll|js|php`) → stage1 → stage2 → stage3 → stage4, identyczny IR i binarki, narzędzia
zbudowane natywnie, test zgodności tylko narzędziami natywnymi. **Stage0 nie jest potrzebny.**

## Testy

`tests/conformance/*.zsharp` (7 programów: arytmetyka/int64, napisy UTF-8, tablice/COW, sterowanie, klasy/domknięcia, wyjątki, system/pliki/procesy), `tests/m3`, `tests/std`,
`tests/conc` (zadania, kanały, współbieżny serwer HTTP) i `tests/uni` (Unicode) z zapisanymi wynikami `.out`/`.rc`. Uruchamiane drogami `zsc`, `zzc`, `zsi`, `zst-{js,php,cpp,rust}` (`tests/run_conformance.sh <tryb> [filtr]`);
`conc` i `uni` tylko w `zsc`/`zzc`, `std/net_client` ręcznie (wymaga serwera).
Uwaga: odwołania do `zsc/tests/native/run_diff.sh` w starszych dokumentach dotyczą skryptu, którego nie ma w archiwum; zastępuje go powyższy zestaw.

## Różnice względem interpretera stage0 (świadome decyzje)

Zachowanie natywne jest definicją odniesienia (patrz SPEC):
`upper/lower/ord` w backendach natywnych są UTF-8 (cele `zst`: ASCII/bajty); `replace` z pustym wzorcem zwraca tekst bez zmian; nieznana funkcja to błąd kompilacji (nie wykonania);
`Process.run` nieistniejącego polecenia daje status 127; argumenty `echo` są obliczane przed wypisaniem; odczyt niezdefiniowanej zmiennej to błąd wykonania.

## Czego nie ma / nie zweryfikowano

- Platformy inne niż Linux x86-64, kompilacja skrośna, aarch64/macOS/Windows: macierz CI (`.github/workflows/ci.yml`) jest przygotowana, **nie była uruchomiona**.
- Cele `zst-php` i `zst-rust` nie były uruchamiane w tej sesji (brak `php`/`rustc` w środowisku); `zst-js` i `zst-cpp` — tak.
- Python/Go jako cele `zst`.
- Wątki systemowe, wywłaszczanie, `Task`/`Channel` w `zst` i w interpreterze `zsi`.
- TLS po stronie serwera, certyfikaty klienta; NFKC/NFKD i pełna tablica collation (DUCET); odwzorowania wieloznakowe wielkości liter (`ß` → `SS`).
- Statyczna analiza typów, widoczność stałych klas, narzędzia (`zls`: nawigacja między modułami, rename; `ztest`: pokrycie; menedżer pakietów z lockfile) — bez zmian w tej sesji.
- Prawdziwy frontend `cc1` dla gcc (zzc jest sterownikiem).

## Bootstrap

| Etap | Stan |
|---|---|
| zsc kompiluje zsc do `.zbc` (s1=s2=s3) | ✅ |
| binarki standalone (zsc, zsi, zst, zzc, z#) bez źródeł | ✅ (runtime = stage0) |
| kod natywny bez Rusta (C/LLVM) dla programów w podzbiorze | ✅ |
| **zsc skompilowany natywnie kompiluje zsc (stage3)** | ✅ — `scripts/stage3.zsharp`: zsc2 (z interpretera) → zsc3 → zsc4; wygenerowany C dla zsc (15 tys. linii) identyczny dla interpretera i wszystkich etapów; natywny zsc ~7× szybszy (2,3 s vs 17 s) |
| bytecode VM / JIT | ❌ |

## Kiedy poważne narzędzia w Z#?

* **Już teraz (stage0/standalone):** pełny język (klasy, moduły, domknięcia) uruchamiany przez interpreter; sprawdza się dla narzędzi CLI, skryptów, kompilatorów (zsc/zst/zzc/z# same są tego dowodem), z kosztem wydajności interpretera AST w Rust. Dystrybucja: `zsi --compile` → jeden plik.
* **Narzędzia natywne i szybkie (C/LLVM):** dziś tylko styl „funkcje + tablice + napisy + wyjątki" (jak `z#` — to realne narzędzie CLI). Do pisania typowych narzędzi z klasami i modułami potrzebne są kamienie milowe:

| # | Kamień milowy | Odblokowuje |
|---|---|---|
| M1 | ✅ `lib/link.zsharp` linkuje moduły (funkcje, klasy) dla C, LLVM, zst js/php/cpp/rust; brak: kod top-level w module | podział na pliki, biblioteki funkcji |
| M2 | ✅ klasy (`lib/classes.zsharp`: lowering do funkcji + obiekty w runtime) i wyjątki-klasy; brak: statyczne pola, `abstract` egzekwowane, widoczność private/protected egzekwowana przez `lib/visibility.zsharp` (E0150/E0151) | kompilatory/duże narzędzia natywnie, **stage3 ✅** |
| M3 | ✅ operatory bitowe, variadic, domknięcia, funkcje strzałkowe, named args (funkcje i metody), spread (wywołania **i literały tablic `[...$a]`** — `lib/spreadlit.zsharp`), pola statyczne, `map/filter/reduce/…`; brak: domknięcia w zst js (brak runtime JS w archiwum) | idiomatyczny kod, callbacki |
| M4 | ✅ **ZAMM**: chained arenas per ramka, promocja ucieczek, bariera zapisu, regiony pętli (`docs/MEMORY.md`, `ZS_MEM_STATS`, testy `tests/m4/`); bez GC, zgodnie ze SPEC | długo żyjące procesy, serwery |
| M5 | stdlib ✅ (`docs/STDLIB.md`): json, toml, regex, time, path, os, net (HTTP, HTTPS przez `curl`), strefy czasowe (reguły EU/US/AU/NZ), regex lookbehind, `\p{..}` i flaga `u` (przybliżone tablice Unicode) | narzędzia „na serio" |
| M6 | ✅ VM bajtkodowa w stage0 (`vm.rs`, leniwa, z fallbackiem do interpretera) + `zsi --jit` (kompilacja natywna z cache, fallback do VM) — `docs/VM.md`; przyspieszenie VM umiarkowane | wydajny REPL / skrypty |

Orientacyjnie (przy pracy etatowej jednej osoby/zespołu z AI): M1–M3 ≈ kilka–kilkanaście sesji tej wielkości (backendy już mają fundament i testy różnicowe), M4–M5 kolejne. **Realistyczny moment „poważnych narzędzi natywnie w Z#": po M1+M2+M3 (stage3 = dowód).** Do tego czasu: poważne narzędzia pisz w pełnym Z# i dystrybuuj jako standalone.

## Aktualizacja: stage3 osiągnięty
Natywny `zsc` (C, bez interpretera w kompilatorze) kompiluje sam siebie do punktu stałego. Dla narzędzi pisanych w stylu zsc (klasy, moduły, wyjątki, tablice, napisy) droga natywna jest otwarta. Ograniczenia: uproszczone `System.resolveImport` (Workspace przez `Z#.toml`), widoczność sprawdzana zachowawczo (E0150/E0151; stałe klas bez widoczności), typy parametrów klas sprawdzane luźno (dowolny obiekt), błędy linkowania/lowering wskazują plik wejściowy zamiast modułu źródłowego (numer linii z modułu).
Dalej: własny TLS dla `Std.Net`, VM/JIT (M6), domknięcia w zst js, pełne tablice Unicode.

## Aktualizacja: extern i składnia w narzędziach natywnych
- `extern "lib" { func f(int $a, string $s): int; }` — **zzc, zsc, zsi** (C i LLVM) oraz **zst** (cele c, cpp, rust). Typy: `int/bool` → `int64_t`, `float` → `double`, `string` → `const char *` (`null` ↔ `NULL`), wynik także `void`; `...$x` = variadic. `extern "m";` dodaje `-lm`. Cele **js/php** nie mają dostępu do libc — `extern` daje tam jawny błąd `E0101`.
- `using R as $v { }` (wywołuje `close()` jeśli klasa je ma), `await $x` (synchronicznie, jak stage0) i zagnieżdżone `func` działają we wszystkich backendach (`lib/syntaxlit.zsharp`).
- Test różnicowy (interpreter stage0 vs zzc, zsc, zst c/cpp/rust/js) szerokiego programu: klasy, interfejsy, abstract, static, const, instanceof, domknięcia, match, switch, wyjątki, operatory, variadic, argumenty nazwane — identyczne wyjścia.
- Nadal poza zakresem (propozycje API w SPEC, nie składnia): `Task`, współbieżność, `File.open`, `Process.start`, `HttpServer`, `Desktop`.
- Weryfikacja zsc/zsi odbyła się na LLVM 18 (`ZS_ALLOW_OLD_LLVM=1`), nie na wymaganym 21.

## Aktualizacja: LLVM-C API (zsc, zsi)
`zsc` kompiluje przez LLVM-C API (extern → `libzsllvm.so` → LLVM 21) zamiast procesów `opt`/`llc`; `zsc jit` i `zsi --orc` wykonują program w procesie (ORC LLJIT). Fallback na narzędzia, gdy mostu brak. Szczegóły: `docs/LLVM_API.md`. Zweryfikowano na LLVM 18; LLVM 21 do sprawdzenia u użytkownika.

## Aktualizacja: samowystarczalność i importy
- zzc, zsc, zst nie wymagają Z-Sharp w systemie: `Std.*` i źródła runtime są wkompilowane (`lib/embedded.zsharp`, `lib/rtroot.zsharp`), a zst wkompilowuje też swoje runtime. Wyjątki: `libzsllvm.so` (most LLVM-C) i narzędzia systemowe (cc/clang, rustc, node, php).
- Składnia importu: `import Workspace.x;` (manifest) ≠ `import plik/modul;` (plik względem importującego) — zob. SPEC §9.2.
