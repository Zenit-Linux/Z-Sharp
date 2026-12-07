# Skrypt budowania `.build`

`.build` to odpowiednik `build.rs` z Rusta w świecie Z#: zwykły program Z# w katalogu pakietu (obok `Z#.toml`), który wykonuje się
**przed kompilacją** i może generować kod, włączać cechy, ustawiać flagi oraz dodawać argumenty linkera.

```
app/
├── Z#.toml
├── .build            # <- skrypt budowania (wykrywany automatycznie)
└── src/main.zsharp
```

`z# new app --build` tworzy szablon. W `Z#.toml`: `build = "tools/gen.zsharp"` wskazuje inny plik, `build = false` wyłącza.

## Uruchamianie

`z# build`, `z# run`, `z# check` i `z# test` uruchamiają `.build` przez `zsi` (z cache). Samo `.build`: `z# prebuild`
(`--rebuild-script` ignoruje cache). Kod wyjścia ≠ 0 albo dyrektywa `z#:error` przerywa budowanie.

## Dyrektywy (stdout)

Skrypt wypisuje linie `z#:klucz=wartość`; pozostałe linie są ignorowane (logi pisz na stderr: `eecho`).

| Dyrektywa | Działanie |
|---|---|
| `z#:feature=NAZWA` | włącza cechę zadeklarowaną w `[features]` |
| `z#:flag=NAZWA` | ustawia flagę dla `@when("NAZWA")` |
| `z#:env=NAZWA=WARTOŚĆ` | zmienna środowiskowa dla kompilatora i uruchamianego programu |
| `z#:module=NAZWA=ŚCIEŻKA` | dodaje człon `Workspace.NAZWA` (np. plik wygenerowany w `ZS_OUT_DIR`) |
| `z#:link-lib=NAZWA` | `-lNAZWA` (zsc `--ldflags`) |
| `z#:link-search=KATALOG` | `-LKATALOG` |
| `z#:link-arg=ARG` | surowy argument linkera |
| `z#:rerun-if-changed=ŚCIEŻKA` | uruchom ponownie, gdy plik/katalog jest nowszy niż poprzedni wynik |
| `z#:rerun-if-env-changed=ZMIENNA` | uruchom ponownie, gdy zmieni się wartość zmiennej |
| `z#:warning=TEKST` | ostrzeżenie dla użytkownika |
| `z#:error=TEKST` | błąd, przerywa budowanie |

Bez żadnej dyrektywy `rerun-if-*` skrypt wykonuje się przy każdej budowie. Zmiana profilu, backendu lub zestawu cech też wymusza
ponowne uruchomienie. Wynik jest zapisywany w `target/<profil>/build/out/state.txt`.

`z#:link-*` działają z backendem `zsc` (`--ldflags`); `zzc` (`--backend gcc`) nie ma w 0.2 odpowiednika i `z#` ostrzega, że je pomija.

## Środowisko skryptu

`ZS_BUILD=1`, `ZS_PKG_NAME`, `ZS_PKG_VERSION`, `ZS_PKG_DIR`, `ZS_EDITION`, `ZS_PROFILE` (`debug`/`release`), `ZS_BACKEND`,
`ZS_FEATURES` (lista), `ZS_FEATURE_<NAZWA>=1` dla każdej włączonej cechy (wielkie litery, `-` → `_`), `ZS_OUT_DIR`
(katalog na wygenerowane pliki), `ZS_TARGET_OS`, `ZS_TARGET_ARCH`. Katalog roboczy to katalog pakietu.

## Przykład: generowanie kodu i wykrywanie systemu

```php
#!/usr/bin/env zsi
import Std.Os;
import Std.Sh;

$out = System.env("ZS_OUT_DIR");
Sh.mkdirp($out);
Sh.write($out . "/version.zsharp", "namespace Version;\nfunc build(): string { return \"" . Sh.date("%Y-%m-%d") . "\"; }\n");

echo "z#:module=Version=" . $out . "/version.zsharp";   # import Workspace.Version;
echo "z#:rerun-if-changed=.build";

if (Os.which("sqlite3") !== null) { echo "z#:feature=sqlite"; echo "z#:link-lib=sqlite3"; }
if (System.os() === "linux") { echo "z#:flag=posix"; }
```

W kodzie: `import Workspace.Version;` oraz `@when("posix")`.

## API w Z# (rdzeń)

`Workspace.buildscript`: `parseOutput($stdout)`, `scriptEnv`, `needsRun`, `run($manifest, $opcje)`, `apply($wynik, $cechy)`.
Kopia w podzbiorze natywnym jest w `wrapper/src/main.zsharp` (`parse_build_output`, `run_build_script`, `prepare_package`); wzorcem
i miejscem testów jest `lib/buildscript.zsharp` (`tests/features_test.zsharp`).
