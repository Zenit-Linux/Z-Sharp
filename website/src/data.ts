export type Health = "done" | "partial" | "planned";

export interface Milestone { id: string; title: string; health: Health; done: string[]; todo: string[]; unlocks: string; }

export const MILESTONES: readonly Milestone[] = [
  { id: "M1", title: "Moduły i linker", health: "done", unlocks: "podział na pliki, biblioteki funkcji",
    done: ["lib/link.zsharp: funkcje i klasy dla C, LLVM, zst"], todo: ["kod top-level w module"] },
  { id: "M2", title: "Klasy i wyjątki", health: "done", unlocks: "duże narzędzia natywnie (stage3)",
    done: ["lowering klas do funkcji + obiekty w runtime", "klasy wyjątków", "stage3: zsc kompiluje zsc"], todo: ["egzekwowanie private/abstract"] },
  { id: "M3", title: "Idiomatyczny kod", health: "done", unlocks: "callbacki, kod w stylu PHP",
    done: ["domknięcia i funkcje strzałkowe", "argumenty nazwane, variadic, spread w wywołaniach", "spread w literale tablicy [...$a]", "pola statyczne", "map/filter/reduce/each/find/any/all/sum/usort"],
    todo: ["domknięcia w zst js (brak runtime/zs_runtime.js w repozytorium)"] },
  { id: "M4", title: "Zwalnianie pamięci", health: "done", unlocks: "długo żyjące procesy, serwery",
    done: ["ZAMM: areny per ramka (chained arenas), bez GC", "promocja ucieczek: return, bariera zapisu, statyki, wyjątki", "regiony pętli z analizą żywotności", "ZS_MEM_STATS, testy obciążeniowe"],
    todo: ["kompaktowanie dużych aren", "analiza ucieczki w SSA (mniej kopiowania)"] },
  { id: "M5", title: "Biblioteka standardowa", health: "done", unlocks: "narzędzia „na serio”",
    done: ["20 modułów Std.*: json, toml, regex, time, path, os, net, base64, hash, csv, random, text, gzip, unicode, uni, args, log, sh, suse, test", "prymitywy System/File/Socket w runtime C", "HTTPS (klient TLS, weryfikacja certyfikatu) i bajtowe sockety", "Std.Gzip z dynamicznym Huffmanem"],
    todo: ["TLS po stronie serwera", "regex: pełny Unicode"] },
  { id: "M6", title: "VM bajtkodowa i JIT", health: "partial", unlocks: "wydajny REPL i skrypty", done: ["zsi: kompilacja natywna z cache (ciepłe uruchomienie ≈ 6 ms)", "zsi --jit: ORC JIT przez LLVM"], todo: ["szybsza reprezentacja wartości w VM", "JIT in-process"] },
  { id: "M7", title: "Współbieżność kooperacyjna", health: "done", unlocks: "serwery obsługujące wielu klientów naraz",
    done: ["Task.spawn/await/yield/sleep/cancel, await na zadaniach", "Channel: bufor i rendezvous, zamykanie, tryRecv", "własne stosy C i stosy aren ZAMM, wspólna arena trwała", "planista z poll dla gniazd i timerów, wykrywanie zakleszczeń", "Net.serveConcurrent"],
    todo: ["wątki systemowe i wywłaszczanie", "select na wielu kanałach", "Task w zst i w interpreterze zsi"] },
  { id: "M8", title: "Unicode", health: "partial", unlocks: "poprawne polskie znaki w wbudowanych funkcjach",
    done: ["upper/lower/ord w UTF-8 (UCD 15.0)", "Std.Uni: NFC/NFD, fold, kategorie, klasy łączące", "collation z dostrojeniem pl (a < ą < b)"],
    todo: ["NFKC/NFKD", "pełna tablica collation (DUCET)", "odwzorowania wieloznakowe (ß → SS)", "parytet w celach zst"] },
  { id: "M9", title: "Platformy i weryfikacja", health: "partial", unlocks: "wiarygodność łańcucha narzędzi",
    done: ["bootstrap zweryfikowany na LLVM 21.1.8 (punkt stały)", "SEED=zzc, odtwarzalne embedded.zsharp", "macierz CI przygotowana (Linux x86-64/aarch64, macOS, WSL)"],
    todo: ["uruchomienie CI na aarch64, macOS i Windows", "zst: cele Python i Go"] },
  { id: "M10", title: "Edycje, cechy i .build", health: "partial", unlocks: "kod warunkowy, generowanie kodu, bezpieczna ewolucja języka",
    done: ["edycje jako wersje języka (edition = \"0.2\"), nie daty", "[features] w Z#.toml: default, zależności, --features/--no-default-features/--all-features", "@when(feature/flag/os/arch/profile/backend/edition) z not/all/any", "skrypt .build z dyrektywami z#: i cache", "Std.Sh: ponad 80 funkcji POSIX zamiast wywoływania poleceń", "numeracja: Z# 0.3, zsi/zzc 0.2, zsc/zst 0.1, Tools 0.0.1"],
    todo: ["weryfikacja pierwszym przebiegiem CI (napisane bez toolchaina)", "cechy zależności dep/feature", "link-* dla zzc"] },
  { id: "M11", title: "Runtime w Z# (cel 0.5)", health: "planned", unlocks: "samowystarczalny Z# bez C w runtime",
    done: ["inwentarz 157 funkcji (runtime/PORT.toml), 21 w stanie both", "18 wbudowanych napisanych w Z# (ZS_RT=z) z testem parytetu", "scripts/runtime_status.zsharp (--check, --write)", "plan etapów 0.2–0.5 (docs/RUNTIME.md)"],
    todo: ["0.3: reszta czystych funkcji wbudowanych w Z# (has_key, join, trim, split, upper/lower, sort…)", "0.4: System/File/Directory/Process na syscallach", "0.5: gniazda, zadania, ZAMM — 100% w Z#"] },
];

export interface StdModule { name: string; file: string; summary: string; functions: readonly string[]; }

export const STDLIB: readonly StdModule[] = [
  { name: "Std.Json", file: "stdlib/json.zsharp", summary: "JSON (RFC 8259)", functions: ["decode", "encode", "encodePretty", "valid"] },
  { name: "Std.Toml", file: "stdlib/toml.zsharp", summary: "TOML 1.0", functions: ["decode", "encode"] },
  { name: "Std.Regex", file: "stdlib/regex.zsharp", summary: "wyrażenia regularne (silnik z cofaniem)", functions: ["compile", "test", "fullMatch", "find", "findAll", "replace", "split", "escape"] },
  { name: "Std.Time", file: "stdlib/time.zsharp", summary: "zegar, kalendarz, ISO 8601, strftime", functions: ["nowSeconds", "nowMillis", "nowNanos", "monotonic", "sleep", "localOffset", "make", "fromUnix", "toUnix", "local", "weekday", "yearDay", "isLeap", "daysInMonth", "add", "addDays", "addMonths", "diff", "compare", "startOfDay", "toIso", "parseIso", "format", "parse", "formatDuration", "parseDuration"] },
  { name: "Std.Path", file: "stdlib/path.zsharp", summary: "ścieżki POSIX", functions: ["isAbs", "parts", "normalize", "join", "dirname", "basename", "ext", "stem", "withExt", "split", "relative", "absolute", "isSubpath", "expandHome"] },
  { name: "Std.Os", file: "stdlib/os.zsharp", summary: "środowisko, pliki, procesy", functions: ["platform", "arch", "cpus", "hostname", "pid", "args", "env", "setEnv", "unsetEnv", "environ", "cwd", "chdir", "home", "tempDir", "exit", "stat", "isFile", "isDir", "exists", "size", "readFile", "readLines", "writeFile", "appendFile", "mkdir", "remove", "removeAll", "rename", "copy", "list", "walk", "realpath", "chmod", "symlink", "readlink", "mkdtemp", "run", "exec", "shell", "which"] },
  { name: "Std.Net", file: "stdlib/net.zsharp", summary: "TCP/UDP/DNS, URL, klient HTTP/HTTPS (TLS), serwer HTTP (też współbieżny), bajtowe sockety", functions: ["connect", "connectTls", "listen", "accept", "read", "readAll", "readBytes", "readAllBytes", "write", "writeBytes", "close", "setTimeout", "localAddr", "peerAddr", "udpBind", "sendTo", "recvFrom", "resolve", "parseUrl", "urlEncode", "urlDecode", "buildQuery", "parseQuery", "request", "get", "post", "put", "delete", "serve", "serveConcurrent", "readRequest", "response"] },
  { name: "Std.Base64", file: "stdlib/base64.zsharp", summary: "Base64 (standardowy i URL-safe), bajty, hex", functions: ["encode", "decode", "encodeUrl", "decodeUrl", "encodeBytes", "decodeBytes", "valid", "hexEncode", "hexDecode"] },
  { name: "Std.Hash", file: "stdlib/hash.zsharp", summary: "SHA-256, SHA-1, MD5, HMAC-SHA256, CRC-32, Adler-32, FNV-1a", functions: ["sha256", "sha1", "md5", "hmacSha256", "crc32", "adler32", "fnv1a", "sha256Bytes", "sha1Bytes", "md5Bytes", "hmacSha256Bytes"] },
  { name: "Std.Csv", file: "stdlib/csv.zsharp", summary: "CSV (RFC 4180)", functions: ["parse", "parseHeader", "encode", "encodeHeader"] },
  { name: "Std.Random", file: "stdlib/random.zsharp", summary: "deterministyczny generator Rng (xorshift128), uuid4, shuffle, sample", functions: ["uuid4", "shuffle", "sample"] },
  { name: "Std.Text", file: "stdlib/text.zsharp", summary: "format, wielkość liter, slug, wrap, truncate, levenshtein", functions: ["format", "lines", "words", "isBlank", "capitalize", "title", "implode", "snake", "kebab", "camel", "slug", "truncate", "wrap", "indent", "dedent", "center", "countOf", "commonPrefix", "levenshtein"] },
  { name: "Std.Gzip", file: "stdlib/gzip.zsharp", summary: "DEFLATE/gzip/zlib; kompresja z dynamicznym Huffmanem", functions: ["compress", "decompress", "decompressText", "deflate", "inflate", "inflateText", "zlibCompress", "zlibDecompress", "zlibDecompressText", "isGzip", "compressFile", "decompressFile"] },
  { name: "Std.Unicode", file: "stdlib/unicode.zsharp", summary: "punkty kodowe, wielkość liter, kategorie, szerokość kolumn (czysty Z#)", functions: ["codepoints", "fromCodepoints", "length", "reverse", "charAt", "upper", "lower", "swapcase", "title", "capitalize", "fold", "equalsFold", "isLetter", "isUpper", "isLower", "isDigit", "isSpace", "isPunct", "isAlnum", "isMark", "category", "width", "padLeft", "padRight"] },
  { name: "Std.Uni", file: "stdlib/uni.zsharp", summary: "pełny Unicode (UCD 15.0): NFC/NFD, fold, kategorie, collation z dostrojeniem pl (backendy natywne)", functions: ["normalize", "nfc", "nfd", "isNormalized", "upper", "lower", "fold", "category", "combining", "version", "sortKey", "compare", "sort"] },
  { name: "Std.Args", file: "stdlib/args.zsharp", summary: "parser argumentów wiersza poleceń", functions: ["parse", "usage"] },
  { name: "Std.Log", file: "stdlib/log.zsharp", summary: "prosty logger (poziomy, plik, JSON)", functions: ["setLevel", "setFile", "debug", "info", "warn", "error"] },
  { name: "Std.Sh", file: "stdlib/sh.zsharp", summary: "skrypty powłokowe w Z#: polecenia POSIX jako funkcje (mkdir, rm, cp, mv, touch, cat, ls, findFiles, chmod, tr, diff…), obserwacja plików", functions: ["quote", "cmdline", "run", "sh", "check", "mkdir", "mkdirp", "rmdir", "rm", "cp", "mv", "ln", "touch", "cat", "write", "append", "tee", "ls", "findFiles", "du", "mktemp", "install", "truncate", "cmp", "chmod", "parseMode", "sha256sum", "md5sum", "sortLines", "uniq", "tr", "seq", "paste", "diff", "diffFiles", "grepTree", "getenv", "setenv", "uname", "sleep", "date", "timeIt", "snapshot", "changed", "watch"] },
  { name: "Std.Suse", file: "stdlib/suse.zsharp", summary: "skrypty dla openSUSE (zypper, os-release)", functions: ["osRelease", "exec", "dryRun"] },
  { name: "Std.Test", file: "stdlib/test.zsharp", summary: "minimalny framework testowy (używa go ztest)", functions: ["eq", "ne", "ok", "isNull", "contains", "throws", "fail", "same"] },
];

export interface Example { id: string; title: string; description: string; code: string; }

export const EXAMPLES: readonly Example[] = [
  { id: "hello", title: "Witaj, Z#", description: "Zmienne, tablice, pętla foreach.",
    code: `import System;

func main(): void {
    $name = "Z#";
    $numbers = [10, 20, 30];
    $sum = 0;
    foreach ($numbers as $n) { $sum += $n; } # suma
    echo "Hello from " . $name . " " . $sum;
}

main();` },
  { id: "closures", title: "Domknięcia i spread", description: "Funkcje strzałkowe, reduce i rozwinięcie tablic [...$a] (M3).",
    code: `$a = [1, 2, 3];
$b = [...$a, 4, ...[5, 6]];
$double = fn($x) => $x * 2;
echo map($b, $double);
echo reduce($b, fn($acc, $x) => $acc + $x, 0);` },
  { id: "classes", title: "Klasy i wyjątki", description: "Dziedziczenie, konstruktor, wyjątki.",
    code: `class Shape {
    public $name;
    public func __construct($name) { $this->name = $name; }
    public func area() { throw new Exception("abstract"); }
}
class Square extends Shape {
    public $side;
    public func __construct($side) { parent.__construct("square"); $this->side = $side; }
    public func area() { return $this->side * $this->side; }
}
try { echo (new Square(4))->area(); }
catch (Exception $e) { echo $e->getMessage(); }` },
  { id: "stdlib", title: "Biblioteka standardowa", description: "JSON i czas z Std.*.",
    code: `import Std.Json;
import Std.Time;

$doc = Json.decode("{\\"name\\": \\"Z#\\", \\"tags\\": [1, 2]}");
echo $doc["name"], count($doc["tags"]);
echo Time.toIso(Time.fromUnix(0));` },
  { id: "tasks", title: "Zadania i kanały", description: "Współbieżność kooperacyjna (M7): Task.spawn, await, kanały; zsc/zzc.",
    code: `func worker($name, $n) {
    $out = [];
    for ($i = 0; $i < $n; $i++) { $out[] = $name . $i; Task.yield(); }
    return $out;
}

$a = Task.spawn("worker", ["a", 3]);
$sq = Task.spawn(fn($x) => $x * $x, [12]);
echo join(await $a, ","), await $sq;

$c = Channel.make(0);   # rendezvous
Task.spawn(function($c) { for ($i = 1; $i <= 3; $i++) { Channel.send($c, $i * $i); } Channel.close($c); }, [$c]);
while (($v = Channel.recv($c)) !== null) { echo $v; }` },
  { id: "unicode", title: "Unicode i polskie znaki", description: "upper/lower w UTF-8, normalizacja i sortowanie po polsku (Std.Uni, M8).",
    code: `import Std.Uni;

echo upper("żółć gęślą"), lower("JAŹŃ");
$nfd = Uni.nfd("żółć");
echo strlen($nfd), Uni.nfc($nfd) === "żółć";
echo join(Uni.sort(["zebra", "żaba", "ćma", "ząb", "ala", "ąb"], "pl"), " ");` },
  { id: "https", title: "HTTPS i serwer współbieżny", description: "Klient TLS z weryfikacją certyfikatu oraz serwer obsługujący wielu klientów naraz.",
    code: `import Std.Net;

$r = Net.get("https://api.github.com/zen", ["headers" => ["User-Agent" => "z-sharp"]]);
echo $r["status"], $r["body"];

# serwer: zadanie na połączenie
Net.serveConcurrent("127.0.0.1", 8080, function($req) {
    Task.sleep(100);
    return "witaj " . $req["path"];
}, 10);` },
  { id: "features", title: "Cechy, edycje i .build", description: "Kompilacja warunkowa @when(...), [features] w Z#.toml, edycja języka i skrypt .build (0.2).",
    code: `# Z#.toml:  edition = "0.2"   [features] default = ["json"]  tls = ["net"]  net = []
@when(feature = "tls")
func connect($host) { return Net.connectTls($host, 443); }

@when(not(feature = "tls"))
func connect($host) { return Net.connect($host, 80); }

@when(all(os = "linux", profile = "release"))
$mode = "fast";

# .build (przed kompilacją):  echo "z#:feature=tls";  echo "z#:rerun-if-changed=.build";
# z# build --features tls   |   z# features   |   z# edition` },
  { id: "sh", title: "Std.Sh: POSIX bez poleceń", description: "mkdir, touch, cat, cp, mv, rm, find, chmod, tr, diff jako zwykłe funkcje.",
    code: `import Std.Sh;
$d = Sh.mktemp("demo-", true);
Sh.mkdirp($d . "/a/b");
Sh.write($d . "/a/f.txt", "b\na\nb\n");
Sh.cp($d . "/a/f.txt", $d . "/copy.txt");
echo Sh.sortLines(Sh.linesOf($d . "/copy.txt"), ["unique" => true]);
echo join(Sh.diff(["a", "b"], ["a", "c"], "stary", "nowy"), "\n");
Sh.chmod($d . "/copy.txt", "u+x,go-w");
Sh.rm($d, ["recursive" => true]);` },
  { id: "memory", title: "Pamięć (M4)", description: "Długo żyjący proces nie rośnie — areny ZAMM zwalniają pamięć z ramką i iteracją pętli, bez GC.",
    code: `for ($i = 0; $i < 1000000; $i++) {
    $tmp = [$i, "item-" . $i];   # śmieci
}
echo "gotowe";  # ZS_MEM_STATS=1 pokazuje raport aren` },
];

export interface Doc { id: string; title: string; file: string; summary: string; }

export const DOCS: readonly Doc[] = [
  { id: "spec", title: "Specyfikacja języka", file: "SPEC.md", summary: "składnia, typy, moduły, pamięć" },
  { id: "stdlib", title: "Biblioteka standardowa", file: "STDLIB.md", summary: "20 modułów Std.*, Std.Sh z funkcjami POSIX, HTTPS, Unicode (M5, M8, M10)" },
  { id: "status", title: "Status i mapa drogowa", file: "STATUS.md", summary: "narzędzia, bootstrap, kamienie milowe" },
  { id: "concurrency", title: "Współbieżność: Task i Channel", file: "CONCURRENCY.md", summary: "zadania kooperacyjne, kanały, serwer współbieżny (M7)" },
  { id: "memory", title: "Zarządzanie pamięcią", file: "MEMORY.md", summary: "ZAMM — chained arenas (M4)" },
  { id: "vm", title: "VM i JIT", file: "VM.md", summary: "bajtkod, zsi --jit (M6)" },
  { id: "features", title: "Cechy i kompilacja warunkowa", file: "FEATURES.md", summary: "[features], @when(...), flagi i środowisko ZS_* (0.2)" },
  { id: "editions", title: "Edycje", file: "EDITIONS.md", summary: "wersje języka zamiast dat: edition = \"0.2\"" },
  { id: "build", title: "Skrypt .build", file: "BUILD.md", summary: "odpowiednik build.rs: dyrektywy z#:, cache, generowanie kodu" },
  { id: "runtime", title: "Runtime w Z# (plan do 0.5)", file: "RUNTIME.md", summary: "przepisywanie runtime'u z C na Z#: inwentarz, etapy, pomiar" },
  { id: "versioning", title: "Numeracja wersji", file: "VERSIONING.md", summary: "Z# 0.3, zsi/zzc 0.2, zsc/zst 0.1, Tools 0.0.1" },
  { id: "bootstrap", title: "Bootstrap", file: "BOOTSTRAP.md", summary: "od ziarna do punktu stałego (stage4), SEED=zzc, LLVM 21" },
  { id: "ast", title: "Format AST", file: "AST.md", summary: "kanoniczny zapis drzewa" },
  { id: "changelog", title: "Historia zmian", file: "CHANGELOG.md", summary: "co się zmieniło" },
];
