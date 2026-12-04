# Współbieżność kooperacyjna: `Task` i `Channel` (Z# 0.2.0)

Z# ma zadania działające na jednym wątku systemowym i przełączane **kooperacyjnie**: zadanie oddaje sterowanie tylko tam, gdzie
czeka (`await`, `Task.yield`, `Task.sleep`, `Channel.send/recv`, odczyt z gniazda). W środku zwykłego kodu nigdy nie jest
wywłaszczane, więc nie ma wyścigów danych i nie trzeba blokad. Dostępne w backendach natywnych: **`zsc` i `zzc`**.
(`zsi` w trybie interpretera i cele `zst` nie mają `Task`/`Channel` — użyj `zsi --native`/`--jit` albo `zsc`.)

## Zadania

```php
func worker($name, $n) {
    $out = [];
    for ($i = 0; $i < $n; $i++) { $out[] = $name . $i; Task.yield(); }
    return $out;
}

$a = Task.spawn("worker", ["a", 3]);          # nazwa funkcji + tablica argumentów
$b = Task.spawn(fn($x, $y) => $x * $y, [6, 7]); # albo domknięcie
echo join(await $a, ","), await $b;           # await == Task.await
```

| Funkcja | Znaczenie |
|---|---|
| `Task.spawn($f, $args = [])` | tworzy zadanie; `$f` to domknięcie albo nazwa funkcji (literał tekstowy); zwraca uchwyt |
| `Task.await($t)` / `await $t` | czeka na wynik; wyjątek z zadania jest rzucany ponownie u czekającego; dla zwykłej wartości zwraca ją bez zmian |
| `Task.yield()` | oddaje sterowanie innym zadaniom |
| `Task.sleep($ms)` | usypia **tylko to zadanie** (bez innych zadań działa jak `System.sleep`) |
| `Task.id()`, `Task.count()` | numer bieżącego zadania (główne = 0), liczba żywych zadań |
| `Task.done($t)`, `Task.cancel($t)` | czy skończone; zgłoszenie anulowania (zadanie dostaje wyjątek przy następnym czekaniu) |

`await` jest zamieniane na `Task.await` tylko w programach, które używają `Task` albo `Channel`; w pozostałych zostaje tożsamością
jak dotąd. Uchwyty to liczby całkowite z bitem znacznika, więc `await 42` nadal zwraca `42`.

## Kanały

```php
$c = Channel.make(0);                     # pojemność 0 = spotkanie (rendezvous); >0 = bufor
$p = Task.spawn(function($c) { for ($i = 1; $i <= 4; $i++) { Channel.send($c, $i * $i); } Channel.close($c); }, [$c]);
while (($v = Channel.recv($c)) !== null) { echo $v; }
```

`Channel.make($pojemność)`, `send($k, $v)` (blokuje przy pełnym; błąd na zamkniętym), `recv($k)` (blokuje przy pustym; `null` po zamknięciu
i opróżnieniu), `tryRecv($k)` → `[czy, wartość]`, `close`, `len`, `isClosed`.

## Gniazda i serwer HTTP

Gdy istnieją inne zadania, `Socket.accept/read` (także przez TLS) czekają na gotowość deskryptora w planiście (`poll`), a nie blokują
procesu. `Net.serveConcurrent($host, $port, $handler, $maxŻądań = 0)` obsługuje każde połączenie osobnym zadaniem; `Task.sleep` w
handlerze nie wstrzymuje pozostałych klientów (test `tests/conc/net_tasks.zsharp`: 3 żądania po 200 ms kończą się w ~200 ms).

## Zakleszczenie

Gdy wszystkie zadania czekają i nic nie może ich obudzić (brak timerów i deskryptorów), główne zadanie dostaje `Error`
(„Task: zakleszczenie…”) zamiast zawisnąć.

## Model pamięci (ZAMM)

Każde zadanie ma własny stos aren ZAMM (poziomy 1…n) i własny stos C (1 MiB, `mmap` z `MAP_NORESERVE`). Arena poziomu 0 (trwała)
jest wspólna. Wartości przechodzą między zadaniami **wyłącznie jako trwałe**: argumenty, wynik zadania i elementy kanału są
kopiowane głęboko do poziomu 0, więc nie są zwalniane przed końcem programu — przy bardzo wielu zadaniach lub komunikatach pamięć
rośnie. Dzielenie obiektów „na żywo” między zadaniami nie jest możliwe (to świadome: brak wspólnych referencji = brak wyścigów).

## Czego nie ma

Wywłaszczania i wątków systemowych (SPEC §22.4 pozostaje otwarte), `select` na wielu kanałach, anulowania przerywającego obliczenia
bez punktów oddania, `Task`/`Channel` w `zst` i w interpreterze `zsi`.
