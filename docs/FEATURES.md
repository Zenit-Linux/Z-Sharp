# Cechy (features) i kompilacja warunkowa

Cechy pozwalają włączać i wyłączać opcjonalne części pakietu — tak jak `[features]` i `#[cfg(...)]` w Ruście, ale w składni Z#.
Dostępne od Z# 0.2 (edycja `0.2`, zob. [EDITIONS.md](EDITIONS.md)).

## 1. Deklaracja w `Z#.toml`

```toml
[package]
name    = "app"
version = "0.1.0"
edition = "0.2"
entry   = "src/main.zsharp"

[features]
default = ["json"]        # włączane, gdy nie podano --no-default-features
json    = []
net     = []
tls     = ["net"]         # włączenie `tls` włącza też `net`
full    = ["tls", "json"]
```

Reguły walidacji (`lib/manifest.zsharp`): nazwa cechy to litery, cyfry, `_`, `-`; wartości to tablice nazw innych cech;
nieznana cecha, cykl zależności albo nieistniejąca cecha w `default` kończą się błędem `Z#.toml: ...`.

## 2. Wybór cech

```
z# build --features tls,json      # też -F tls ; flagę można powtarzać
z# build --no-default-features
z# build --all-features
z# features --features tls        # pokaż, co byłoby włączone: [x] net, [x] tls
```

Włączone cechy trafiają do narzędzi przez zmienną środowiskową `ZS_FEATURES` (lista po przecinku). Skrypt [`.build`](BUILD.md) może
włączyć kolejne cechy dyrektywą `z#:feature=NAZWA`.

## 3. Atrybut `@when(WARUNEK)`

Atrybut to osobna składnia (znak `@`), niezwiązana z komentarzami — komentarze w Z# to zawsze `#`. Stoi w osobnej linii tuż przed elementem
i jest konsumowany przed parserem przez `zsi`, `zsc`, `zzc` i linker modułów (`features.load`), więc sam parser go nie widzi.
Składnia istnieje od edycji 0.2; w edycji 0.1 użycie `@when` to błąd z podpowiedzią (`ustaw edition = "0.2"`). Dotyczy **następnego elementu**:

| Element | Zakres |
|---|---|
| funkcja, klasa, interfejs, trait, metoda | do `}` zamykającego pierwszy blok `{ }` |
| `import ...;`, `$x = ...;`, `echo ...;`, `const ...;`, deklaracja metody w interfejsie | do `;` na głębokości 0 |
| `if`, `try` | blok plus łańcuch `else`/`elseif`/`catch`/`finally` |

Kilka atrybutów pod rząd łączy się spójnikiem „i”. Wyłączony element jest zastępowany spacjami i znakami nowej linii, więc numery
linii w komunikatach błędów pozostają poprawne.

```php
@when(feature = "tls")
func connectTls($host) { return Net.connectTls($host, 443); }

@when(all(os = "linux", not(feature = "tls")))
import Std.Suse;

@when(profile = "release")
@when("fast_math")
$mode = "fast";
```

### Składnia warunku

```
WARUNEK := klucz = "wartość"        porównanie z konfiguracją
         | "nazwa"                   skrót dla flag = "nazwa"
         | not(WARUNEK)
         | all(WARUNEK, ...)         wszystkie (all() = prawda)
         | any(WARUNEK, ...)         dowolny (any() = fałsz)
```

| Klucz | Znaczenie |
|---|---|
| `feature` | cecha jest włączona |
| `flag` | flaga ustawiona przez `.build` (`z#:flag=`) lub `ZS_FLAGS` |
| `os` | `System.os()`, np. `"linux"` |
| `arch` | `System.architecture()`, np. `"x86_64"` |
| `profile` | `"debug"` albo `"release"` |
| `backend` | `"c"`, `"llvm"`, `"gcc"`, `"zsi"`, `"check"` |
| `edition` | edycja pakietu: `"0.2"`, `">=0.2"`, `"<0.2"`, `">0.1"`, `"<=0.1"`, `"=0.2"` |

Błędny warunek (zły klucz, brak nawiasu) jest błędem kompilacji z numerem linii; `zlint` zgłasza go jako **Z060**, a nieznany atrybut
`@nazwa` jako informację **Z061**. Nieznany atrybut przy kompilacji to błąd (znany jest tylko `when`).

## 4. Konfiguracja ze środowiska

| Zmienna | Znaczenie |
|---|---|
| `ZS_FEATURES` | włączone cechy (po przecinku) |
| `ZS_FLAGS` | flagi (po przecinku) |
| `ZS_PROFILE` | `debug` (domyślnie) lub `release` |
| `ZS_BACKEND` | `c`, `llvm`, `gcc`, ... |
| `ZS_EDITION` | wymusza edycję (ma pierwszeństwo przed `Z#.toml`; do testów) |
| `ZS_EXTRA_MEMBERS` | `nazwa=ścieżka;...` — dodatkowe człony `Workspace.nazwa` z `.build` |

`z#` ustawia je przed każdym `build`/`run`/`check`/`test`. Możesz je też ustawić ręcznie przy bezpośrednim wywołaniu `zsi`/`zsc`/`zzc`.
Cache kompilacji `zsi --native` uwzględnia te zmienne w kluczu.

## 5. API w Z# (rdzeń)

`Workspace.features`: `config`, `fromEnv`, `parsePred`, `evalPred`, `holds`, `validatePred`, `applyWith($src, $cfg, $plik)`, `apply`, `load($plik)`, `stamp`.
`Workspace.manifest`: `resolve_features($m, $żądane, $noDefault, $all)`.

## 6. Ograniczenia 0.2

- Atrybut dotyczy elementu składniowego; fragmentów wewnątrz wyrażenia nie wyłącza.
- Znak `@` został dodany do leksera; poza atrybutami nie ma innego zastosowania (w napisach i komentarzach, np. `@param`, jest zwykłym tekstem).
- Brak cech zależności (`dep/feature`) — workspace'y łączą się przez `Workspace.*`, cechy dotyczą jednego pakietu.
- `z#` czyta `[features]` własnym, prostym parserem (tablice mogą być wieloliniowe); pełny parser jest w `lib/manifest.zsharp`.
