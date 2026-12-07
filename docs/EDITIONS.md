# Edycje Z#

Edycja to deklaracja pakietu: „ten kod jest pisany dla języka w wersji X”. Dzięki niej język może zmieniać rzeczy, które łamałyby
istniejący kod, bez psucia starszych pakietów. Pomysł pochodzi z edycji Rusta, ale **edycje Z# to wersje, nie daty**: numerujemy je
tak jak wydania języka (`MAJOR.MINOR`).

```toml
[package]
name    = "app"
version = "0.1.0"
edition = "0.2"
```

## Reguły

1. Format `MAJOR.MINOR`, np. `"0.2"`. Łatki (`PATCH`) nigdy nie zmieniają języka, więc nie są częścią edycji. Porównanie jest numeryczne
   (`0.10` > `0.9`).
2. Brak klucza `edition` oznacza edycję `0.1` — starsze pakiety zachowują się dokładnie tak jak przed wprowadzeniem edycji.
3. `z# new` i `z# init` zapisują edycję bieżącą (`0.2`).
4. Narzędzie odrzuca edycję **nowszą** niż własna („zaktualizuj Z#”) oraz nieznaną.
5. Pliki bez manifestu (luźne skrypty) są kompilowane w edycji bieżącej; `ZS_EDITION` wymusza edycję ręcznie.
6. Edycje są niezależne od wersji pakietu i od wersji narzędzi (`zsi 0.2`, `zsc 0.1`, ...). Zob. [VERSIONING.md](VERSIONING.md).
7. Pakiety o różnych edycjach mogą współpracować: każdy plik jest kompilowany według edycji swojego pakietu.

## Tabela edycji

| Edycja | Status | Zmiany językowe |
|---|---|---|
| `0.1` | stabilna | zachowanie sprzed systemu edycji. Składnia atrybutów `@nazwa(...)` nie istnieje: użycie to błąd z podpowiedzią. |
| `0.2` | bieżąca | atrybuty `@when(...)` są częścią składni (kompilacja warunkowa; [FEATURES.md](FEATURES.md)). |

Funkcje narzędziowe — `[features]`, `.build`, `z# features` — działają niezależnie od edycji; edycja bramkuje tylko zmiany **w języku**.
Zmiany planowane w kolejnych edycjach zbierane są w [STATUS.md](STATUS.md); edycja `0.5` zbiegnie się z celem „runtime w całości
w Z#” ([RUNTIME.md](RUNTIME.md)), ale sama zmiana runtime'u nie jest zmianą językową i nie wymaga nowej edycji.

## Polecenia

```
z# edition            # edycja pakietu i ewentualny błąd
z# edition --list     # znane edycje: 0.1, 0.2 (bieżąca)
```

W `@when(...)` można warunkować po edycji: `@when(edition = ">=0.2")`.

## Dodawanie nowej edycji (dla twórców języka)

1. Dopisz wiersz do `edition.table()` w `lib/edition.zsharp` (edycja, klucz, opis) i dodaj ją do `known()`; podnieś `current()`.
2. Bramkuj zmianę pytaniem `edition.has($ed, "klucz")`.
3. Zaktualizuj kopię w `wrapper/src/main.zsharp` (`edition_known`, `edition_current`) oraz tabelę w tym dokumencie.
4. Dodaj testy do `tests/features_test.zsharp`.
