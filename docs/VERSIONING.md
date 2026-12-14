# Numeracja wersji

Od 0.2 każdy komponent ma własną, niezależną wersję w `Z#.toml` (`[package].version`, SemVer `MAJOR.MINOR.PATCH`).

| Komponent | Repozytorium | Wersja |
|---|---|---|
| **Z#** (język, rdzeń, biblioteka standardowa, wrapper `z#`) | Z-Sharp | **0.3.0** |
| **zsi** (interpreter) | zsi | **0.2.0** |
| **zzc** (frontend GCC) | zzc | **0.2.0** |
| **zsc** (kompilator LLVM) | zsc | **0.1.0** |
| **zst** (transpilator) | zst | **0.1.0** |
| **Z# Tools** (zfmt, zlint, ztest, zls, zdoc) | Z-Sharp-Tools | **0.0.1** |

Uwagi:

- Wersje są ustawione świadomie i mogą być **niższe** niż w historii zmian z wcześniejszych sesji (np. zsi miał 0.3.0 w `--version`).
  Obowiązuje ta tabela; starsze wpisy w CHANGELOG zostają jako historia.
- Notacja skrótowa „0.2” oznacza `0.2.0` (analogicznie „0.3” = `0.3.0`); `Z#.toml` wymaga trzech składników.
- **Edycja języka** (`edition`) to osobna oś: `MAJOR.MINOR` języka, zob. [EDITIONS.md](EDITIONS.md). Dziś edycja bieżąca = `0.2`.
- Tagi wydań i adresy binarek w instalatorze (`scripts/Linux-Distributions/install.sh`) wynikają z `version` w `Z#.toml` danego narzędzia.
- Narzędzia Tools mają wspólną wersję `0.0.1` w katalogu głównym i w manifestach poszczególnych narzędzi; `--version` każdego
  zwraca `<narzędzie> 0.0.1`.
- Kamienie milowe: **0.5** = runtime w 100% w Z# ([RUNTIME.md](RUNTIME.md)).
