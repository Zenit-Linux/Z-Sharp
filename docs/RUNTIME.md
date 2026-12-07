# Runtime Z# napisany w Z# — plan do 0.5

**Cel wydania 0.5: 100% runtime'u jest napisane w samym Z#.** Dziś runtime natywny to ok. 1,7 tys. gęstych linii C
(`runtime/native/zs_rt.c`, `zs_native.h`, `zs_unicode.inc`) plus cienka warstwa LLVM (`runtime/llvm/zsllvm.c`). Przepisujemy go
stopniowo, funkcja po funkcji, bez przerywania działania kompilatorów.

## Inwentarz i postęp

`runtime/PORT.toml` zawiera listę funkcji runtime'u (`m_<Moduł>_<metoda>` i `b_<wbudowana>`) ze statusem:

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

Stan: 157 funkcji w inwentarzu (skan definicji `V m_*(...) {` / `V b_*(...) {`; funkcje generowane makrami nie są widoczne),
**21 w stanie `both`** (18 wbudowanych + warianty `*3` w C): `in_array`, `keys`, `values`, `range`, `reverse`, `to_hex`, `is_digit`, `is_alpha`,
`is_alnum`, `is_space`, `is_hex_digit`, `repeat`, `array_slice`, `pad_left`, `pad_right`, `contains`, `starts_with`, `ends_with`.
Nic jeszcze nie jest `z` (C nie został usunięty).

## Jak działa przełącznik `ZS_RT`

Wersje Z# są w `lib/prelude.zsharp` (`portedSource()`). Linker (`prelude_pass` w `lib/link.zsharp`) dokleja je do programu jako zwykłe funkcje,
a emitery (C i LLVM) dają funkcjom użytkownika pierwszeństwo przed wbudowanymi — więc wersja Z# przesłania wersję C bez zmian w emiterach.

| `ZS_RT` | Zachowanie |
|---|---|
| nieustawione / `c` | domyślnie: wbudowane z `runtime/native/zs_rt.c` |
| `z` | funkcje z `prelude.ported()` pochodzą z Z# (zależności `zs_*` są doklejane automatycznie) |

`tests/rt_parity.zsharp` musi dać ten sam wynik (`tests/rt_parity.out`) w obu trybach; CI (`check.yml`, zadanie `rt-parity`) uruchamia go w
`zsc` i `zzc`. Dopiero zielony parytet pozwala przełączyć domyślny tryb funkcji na Z# i usunąć C (`both` → `z`).
Znane różnice: komunikaty błędów typów (Z# zgłasza `Exception` z nazwą funkcji), brak ochrony przed przepełnieniem w `range` przy granicy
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

- stabilny `extern "c"` na wywołania systemowe (jest w `zzc`; backend LLVM do uzupełnienia),
- operacje na surowej pamięci w ZAMM (bajty, wskaźniki) bez narzutu wartości dynamicznych,
- `@when(os = "...")` ([FEATURES.md](FEATURES.md)) do rozdzielenia wariantów platformowych bez preprocesora.

Zob. także [BOOTSTRAP.md](BOOTSTRAP.md) i [MEMORY.md](MEMORY.md).
