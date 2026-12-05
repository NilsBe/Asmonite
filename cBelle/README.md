# cBelle

Ein Compiler für eine Teilmenge von C, geschrieben in genau dieser Teilmenge. Diese Datei beschreibt die Sprache,
den Aufbau des Compilers, wie er geprüft wird, seinen Stand und was noch offen ist. Die Sprache auf Englisch:
`README.en.md`.

## Worum es geht

cBelle ist ein eigenständiger Compiler für ein C-Subset. Er entstand aus dem aBelle-Compiler (`abelle.abel`, Stufe
für Windows x86) und folgt demselben Prinzip:

- eine einzige Quelldatei (`cbelle.c`, derzeit rund 6900 Zeilen mit fünf Back-Ends),
- geschrieben in der Sprache, die er übersetzt, also selbstübersetzend,
- direkte Ausgabe des fertigen Programms, ohne Assembler und ohne Linker:

  | Ziel (`--target`) | Ausgabe | Befehlssatz |
  |---|---|---|
  | `windows-x86` (Vorgabe) | EXE (PE, 32 Bit) für die Konsole oder, mit `#pragma subsystem windows`, mit Fenstern | x86 |
  | `windows-x64` | EXE für Windows x64 (PE32+) | x64 |
  | `windows-arm` | EXE für Windows on ARM mit 32 Bit (PE32, ARMNT) | Thumb |
  | `windows-arm64` | EXE für Windows on ARM (PE32+) | A64 |
  | `linux-x86` | Programm für Linux (ELF, 32 Bit), gegen die libc gelinkt | x86 |
  | `linux-x64` | Programm für Linux auf x64 (ELF, 64 Bit), gegen die libc gelinkt | x64 |
  | `linux-arm64` | Programm für Linux auf ARM64 (ELF, 64 Bit), gegen die libc gelinkt | A64 |
  | `linux-arm` | Programm für Linux auf ARM (ELF, armhf: Raspberry Pi), gegen die libc gelinkt | Thumb |
  | `pico`, `pico2` | Abbild für den RAM ab 0x20000000, für die Konsole des Boards | Thumb-1 |
  | `esp32`, `esp32s3` | Code für den IRAM, Daten für den DRAM | Xtensa |
  | `esp32c3`, `esp32s31` | ein Stück ab 0x40380000 (C3) bzw. 0x2F000000 (S31) | RISC-V (RV32IM) |

- auf Wunsch eine Map für den Asmonite-Debugger (`--map`).

Aufruf: `cbelle <file.c> [<programm>] [--map <file.map>] [-I <ordner>] [--target <ziel>]`
Ohne den zweiten Namen heißt das Programm wie die Quelle mit `.exe` (für ein Board und für Linux ohne Endung). Statt
`--target` kann die Quelle ihr Ziel selbst nennen: `#pragma target esp32`.
Exit-Codes: 0 = ok, 1 = Übersetzungsfehler, 2 = Aufruf- oder Dateifehler, 3 = kein Speicher.
`cbelle --help` (auch `-h`, `-?`, `/?`) zeigt den Aufruf, die Optionen und die Targets (Exit-Code 0).

## Dateien

| Datei | Rolle |
|---|---|
| `cbelle.c` | Der Compiler. Die einzige Datei, die zum Produkt gehört. |
| `cbelle.exe`, `cbelle.map` | Ergebnis von `cbelle.c`, übersetzt mit sich selbst. Müssen zu `cbelle.c` passen (prüft `check.sh`). |
| `boot.c` | Bildet die zehn kernel32-Funktionen mit der C-Bibliothek nach. Nur für den ersten Bau mit einem fremden C-Compiler (gcc und clang nehmen den Teil von `cbelle.c` für Windows, auch auf Linux). cbelle selbst für Linux (`cbelle cbelle.c cbelle_linux --target linux-x86` oder `linux-arm`) braucht ihn nicht: Dort hat `cbelle.c` den Teil über die libc. |
| `x86emu.c` | Kleiner x86-Emulator mit PE-Lader und nachgebildetem kernel32. Nur Prüfwerkzeug für Systeme ohne Windows. |
| `test.c` | Testprogramm im Subset; muss mit gcc und mit cbelle dieselbe Ausgabe und denselben Exit-Code liefern. |
| `check.sh` | Führt die gesamte Prüfung aus (gcc nötig). Endet mit `OK` oder bricht beim ersten Fehler ab. |
| `check.cmd` | Die Prüfung auf Windows, ohne fremden Compiler (mit `set CC=...` auch Stufe A). |
| `errors\*.c`, `errors\run.ps1` | Fehlerhafte Programme mit ihrer erwarteten Meldung; `check.cmd` prüft sie. |
| `imports.c`, `imports.out` | Funktionen aus msvcrt.dll (`cdecl`, `...`), user32.dll und kernel32.dll; nur Windows. |
| `callback.c`, `callback.out` | Funktionen, die Windows aufruft (`__stdcall`, windows-x86 und windows-x64): `CallWindowProcA` und `EnumSystemLocalesA` rufen sie, ihre Adresse als Wert. |
| `includes.c`, `inc\` | `#include` neben der Datei, verschachtelt und über `-I inc\lib`; `check.cmd` prüft Ausgabe und Map. |
| `dbg\` | Der Test im Debugger von Asmonite (`dbg\c.bat` baut ihn mit Delphi 7): `cbelledbg` für x86, `cbelledbg64` für ARM64 (übersetzt `demo.c` mit `--target windows-arm64` und debuggt es über `asmodbg64` auf dem Rechner `winarm`, per ssh), `cbelledbgx64` für x64 (mit `--target windows-x64`, über `asmodbgx64` auf diesem Rechner), `cbelledbgarm` für ARM32 (mit `--target windows-arm`, über `asmodbg` auf `winarm`). |
| `lib\console.c`, `lib\console_text.c` | Die Konsolenfunktionen auf Windows, mit den Namen von aBelle (`print`, `println`, `print_int`, `put_char`, `get_char`, `millis`, `file_read`, `args`, `exit` usw.). Ein Programm holt sie mit `#include "console.c"`; Asmonite gibt `-I cBelle\lib\windows -I cBelle\lib` mit. Ein PC hat keine Pins: `gpio_write` zeigt den Zustand als Zeile. |
| `lib\linux\console.c` | Dieselben Konsolenfunktionen auf Linux (`--target linux-x86`, `linux-x64`, `linux-arm`, `linux-arm64`), über die libc: `write`, `read`, `open`, `lseek`, `clock_gettime`; `args` liest `/proc/self/cmdline`, `exit` schreibt erst, was `printf` noch hält, `println` endet mit `\n`. Ein Programm holt sie mit `-I lib\linux -I lib`. |
| `lib\windows\wifi.c`, `tcp.c` | Das Netz des PCs mit den Funktionen der Boards, damit die Netzbeispiele aus `examples\common` auch auf Windows laufen. `net.c` bleibt dasselbe: `wifi.c` nimmt seine Ethernet-Rahmen auseinander und lässt Windows tun, was sie wollen (ARP über die ARP-Tabelle von Windows, ohne zu warten; Ping über `IcmpSendEcho`, UDP über Sockets; ein Programm ohne Administratorrechte darf keine Rahmen senden). Die Adressen nimmt `dhcp_run` von Windows, `tcp.c` nimmt das TCP von Windows. `wifi_scan` fragt den WLAN-Adapter des PCs (`wlanapi.dll`), `wifi_pings` den Zähler der Pings, die Windows selbst beantwortet. Ein Server (`udp_listen`, `tcp_listen`) braucht auf dem PC sein Ja in der Firewall; Pings von anderen Geräten lässt die Firewall nur mit ihrer Regel „Datei- und Druckerfreigabe (Echoanforderung – ICMPv4 eingehend)“ herein. Dieselben Dateien gelten für x64 und ARM64 (`--target windows-x64`, `windows-arm64`): `wifi.c` sieht im Kopf der eigenen EXE, ob sie für x64 oder ARM64 ist, und rechnet dann mit den Zeigern von Windows zu 8 Bytes (`wl_w64`). |
| `board_test.c`, `board_test.out` | Dasselbe Programm auf Windows und auf dem Pico (`--target pico -I lib\pico -I lib`): jede Zeile prüft einen Teil des Back-Ends; `check.cmd` vergleicht die Ausgabe von Windows und übersetzt es für den Pico und den Pico 2. |
| `lib\pico\console.c` | Die Funktionen der Konsole des Pico an ihren Adressen (`#pragma at`), `gpio_output`, `gpio_write`; `console_text.c` teilen sich beide. |
| `abelle2c.py` | Übersetzt ein Programm von aBelle nach C (`python abelle2c.py datei.abel datei.c -I <ordner>`): Die Rangfolge der Operatoren von aBelle wird die von C (mit Klammern), Locals bekommen ihre Deklaration, `for` rechnet sein Ende einmal. Mit ihm sind die Bibliotheken, Beispiele und Tests unten entstanden. Seit 2026-11-28 sind die C-Dateien die Quellen (ihre Kommentare ohne aBelle, von Hand überarbeitet); `--all` übersetzt sie darum nicht mehr neu. |
| `lib\net.c`, `tcp_frames.c`, `tls.c`, `tls_core.c`, `sha256.c`, `chacha20.c`, `x25519.c`; `lib\pico\wifi.c`, `tcp.c`, `cpuclock.c` | Die Bibliotheken für die Boards: das WLAN, IP (ARP, DHCP, DNS, UDP, Ping, mDNS), TCP, TLS 1.3 mit SHA-256, ChaCha20-Poly1305 und X25519; der Takt des Kerns. `tcp.c` jedes Boards holt `tcp_frames.c` (TCP über die Rahmen des WLANs); so findet `tls.c` mit `#include "tcp.c"` das TCP seines Ziels, auf Windows das von `lib\windows`. |
| `lib\pico2\console.c`, `wifi.c`, `cpuclock.c` | Die Bibliotheken des Pico 2: Der Code ist der des Pico, aber seine Konsole hat ihre Funktionen ab 0x20079E00 (der Pico: ab 0x20039E00), und die Register der Pins des RP2350 liegen anders. Ein Programm für den Pico 2 braucht darum `-I lib\pico2`. |
| `lib\esp32\console.c`, `wifi.c`, `cpuclock.c` | Die Bibliotheken des ESP32: die Funktionen der Konsole an ihren Adressen (`#pragma at`, ab 0x4009C800), die Pins, das WLAN. |
| `..\examples\` | Die Beispiele in C liegen bei denen von Asmonite: `common\` für alle sechs Boards, ein Ordner je Board (`esp32\`, `pico\`, ...), `windows_intel\` für Windows; `check.cmd` übersetzt die in `common\` für jedes Board und für Windows (`-I lib\windows -I lib`; `hello`, `args` und `runs` laufen dabei und vergleichen ihre Ausgabe mit ihren Zeilen `// expect-output:`), die anderen für ihr Board. |
| `tests\*_test.c` | Die Tests der Bibliotheken von aBelle (SHA-256, ChaCha20, X25519, TLS); `check.cmd` lässt sie auf Windows laufen, die letzte Zeile der Ausgabe muss die ihrer Zeile `// output:` sein. |
| `pico_emu.py` | Ein Programm für den Pico ohne Board: im Thumb-Emulator von `abelle\tests\thumbemu.py`, die Funktionen der Konsole in Python. `check.cmd` lässt `board_test` darin laufen (wenn es Python gibt). |
| `esp32_emu.py` | Dasselbe für den ESP32: im Xtensa-Emulator von `abelle\tests\xtemu.py`. |
| `a64_emu.py` | Ein Programm für Windows on ARM64 ohne einen solchen Rechner: die EXE (PE32+) in einem Emulator der A64-Befehle, die cbelle schreibt; die Funktionen der DLLs (Konsole, Dateien im aktuellen Ordner, Heap, Kommandozeile, Zeit, `printf`, `sprintf`, `strlen`, `CharUpperA`) in Python. `check.cmd` lässt darin `test.c`, `imports.c`, `unsigned.c`, `struct_test.c`, `board_test.c`, `console_test.c` und die Windows-Beispiele mit `// expect-output:` laufen, `check.sh` `test.c` (gleiche Ausgabe wie gcc). |
| `longlong_test.c`, `longlong_test.out` | `long long` und `unsigned long long`: jede Operation an ihren Grenzen, Felder, Arrays, Zeiger, Casts, Aufrufe, `printf("%lld")`. Die Ausgabe ist die von gcc; `check.cmd` prüft windows-x64 (direkt) und windows-arm64 (in `a64_emu.py`), `check.sh` linux-x64 und linux-arm64 (in qemu-aarch64). |
| `plan_long_long.md` | Der Arbeitsplan für `long long` auf den 64-Bit-Zielen, mit dem Stand. |
| `unsigned.c`, `unsigned.out` | `unsigned *`, `unsigned`-Arrays, ein Zeiger mit einer Adresse; `check.cmd` vergleicht die Ausgabe (clang gibt dieselbe). |
| `console_test.c`, `console_test.out` | Prüft die Konsolenfunktionen; `check.cmd` vergleicht die Ausgabe. |
| `same_bytes.py` | Werkzeug für Änderungen am Compiler: `python same_bytes.py <cbelle.exe> <ordner>` übersetzt alle Programme (`cbelle.c`, die Testprogramme, `tests\`, die Beispiele in `..\examples`) für jedes ihrer Ziele mit Map in den Ordner, auch die, die für ein Ziel nicht übersetzen (dann zählt ihre Meldung); `python same_bytes.py --compare <a> <b>` nennt jede Datei, die abweicht. Vorher mit der alten, nachher mit der neuen `cbelle.exe`: Programme und Maps müssen Byte für Byte gleich sein. |
| `plan_stufe_a.md` | Der Arbeitsauftrag für Stufe A (mehr C nur im Parser): die Schritte `*p`, mehrere Deklaratoren, `do`/`while`, `switch`, `?:`, Zeigerarithmetik, Komma im `for`, `sizeof` eines Ausdrucks. |
| `plan_x64.md` | Der Arbeitsplan für `--target windows-x64` (Schritte 0 bis 6, mit dem Ergebnis des Versuchs von Hand: Windows hält ein solches Programm unter 2 GB). |
| `winarm_check.py` | Prüft `windows-arm` auf einem Rechner mit Windows on ARM (per ssh, Vorgabe `winarm`): übersetzt die Testprogramme, die Tests der Bibliotheken, die Beispiele mit `// expect-output:` und `cbelle.c`, lässt sie dort laufen und vergleicht; das cbelle für ARM übersetzt sich dort selbst und `cbelle.c` für x86 zur `cbelle.exe` und `cbelle.map` von hier. |
| `run_examples.ps1` | Übersetzt die Beispiele in `..\examples` (für Windows aus `windows_intel\`: `hello.c`, `factorials.c`, ...) und die Tests; ein Windows-Beispiel läuft, seine Ausgabe muss die seiner Zeilen `// expect-output:` sein; ebenso für x64 (direkt, auf einem Windows für x64) und ARM64 (in `a64_emu.py`). `check.cmd` ruft es auf. |

## Regeln für jede Änderung

Diese fünf Eigenschaften sind der Kern der Demonstration und dürfen nicht verloren gehen:

1. **Eine Datei.** Der Compiler bleibt in `cbelle.c`. Ziel: unter 3000 Zeilen.
2. **Gültiges C.** `gcc -std=c99 -pedantic -Wall -Wextra -Werror -funsigned-char -fwrapv` übersetzt die Datei ohne
   Warnung, auch ihren Teil für Linux (`-m32 -D__CBELLE__`). Vom Präprozessor nur die Schalter, die cbelle kennt
   (`#ifdef` für das System: kernel32.dll oder die libc), keine Erweiterungen.
3. **Echte Teilmenge.** Jedes Programm, das cbelle annimmt, ist gültiges C mit derselben Bedeutung (bei 32-Bit-`int`
   und vorzeichenlosem `char`). cbelle darf strenger sein als C, aber nie etwas anders deuten.
4. **Fixpunkt.** cbelle übersetzt sich selbst, und das Ergebnis übersetzt sich Byte für Byte gleich.
5. **Im Subset bleiben.** `cbelle.c` darf nur Sprachmittel verwenden, die cbelle selbst übersetzt. Ein neues
   Sprachmittel muss erst im Compiler vorhanden sein, bevor der Compiler es selbst benutzt.

Nach jeder Änderung `./check.sh` ausführen. Ändert sich der erzeugte Code, vorher `cbelle.exe` und `cbelle.map`
löschen; das Skript legt sie dann neu an.

Stil: Kommentare auf Englisch im Ton von `abelle.abel` (kurze Sätze, was die Funktion tut und was sie zurückgibt),
Maschinencode als Hex-Text mit dem Befehl als Kommentar, Konstantenfamilien mit Präfix (`TK_`, `SK_`, `TY_`, `FX_`,
`JUMP_`).

## Die Sprache

Die verbindliche Beschreibung steht im Kopfkommentar von `cbelle.c`. Kurzfassung:

- **Typen:** `int`, `unsigned`, `char *`, `int *`, `unsigned *`, `struct name *`; `void` für Funktionen ohne Wert;
  auf den 64-Bit-Zielen dazu `long long`, `unsigned long long` und ihre Zeiger (siehe `long long` unten).
- **Oberste Ebene:** `enum { A = 1, B };`, `int x = 5;`, `char *p;`, `int a[10];`, `unsigned u[4];`,
  `char text[80];`, ein Zeiger mit einer Adresse (`unsigned *sio = (unsigned *)0xD0000000;`, die Register eines
  Boards), Funktionen. Hinter einem Typ stehen auch mehrere Deklaratoren, jeder mit seinem eigenen `*`:
  `int a, b = 2, *p, c[4];` (auf oberster Ebene, lokal, im Init von `for` und bei den Feldern einer `struct`:
  `int x, y;`). Die Map nennt jede Variable einzeln.
- **`struct`:** `struct node { int value; struct node *next; int counts[3]; char name[8]; };` auf oberster Ebene.
  Ein Feld ist `int`, `unsigned` oder ein Zeiger (auch auf die eigene `struct`) oder ein Array aus `int`, `unsigned`
  oder `char`; jedes Feld belegt ganze 4-Byte-Wörter, wie C sie auf 32 Bit auch anordnet. Variablen (`struct node g;`)
  und Arrays (`struct node nodes[10];`) nur auf oberster Ebene, sonst ein Zeiger (`struct node *p`, auch als
  Parameter und Rückgabewert). Zugriff `g.value`, `nodes[i].name[j]`, `p->next->value`, `p[i].value`; links vom `=`
  ebenso. `&g`, `&nodes[i]`, `&p->value`, `&text[i]` liefern die Adresse; `sizeof(struct node)` ist eine Konstante.
  Die Register eines Boards lassen sich als `struct` beschreiben: `struct uart *u = (struct uart *)0x60000000;`.
- **`long long`** (nur `windows-x64`, `windows-arm64`, `linux-x64`, `linux-arm64`): `long long`, `unsigned long long`
  (auch `long long int`), `long long *`, `unsigned long long *`; als Local (zwei Slots), Globale (auch mit einem
  Startwert von 64 Bit), Parameter, Rückgabewert, Feld einer `struct`, Array und hinter einem Zeiger, mit jedem
  Operator, als Bedingung und als Argument einer Funktion der DLL oder der libc (ganz in seinem Register:
  `printf("%lld")`). Ein Feld mit 8 Bytes liegt auf einem Vielfachen von 8 in seiner `struct`, und die `struct` wird
  auf ein Vielfaches von 8 aufgerundet, wie Windows und Linux sie anordnen (`CONTEXT` & Co.). Eine Zahl, die nicht in
  32 Bit passt, ist ein `long long` (hex ab `0x8000000000000000` ein `unsigned long long`); `LL` und `ULL` dahinter
  machen sie dazu. Eine solche Zahl passt zu `long long` und `unsigned long long` wie eine kleine zu `int` und
  `unsigned`. `(long long)i` erweitert mit Vorzeichen, `(unsigned long long)u` und ein Zeiger mit Nullen,
  `(int)x` behält die untere Hälfte. Auf den 32-Bit-Zielen und den Boards ist `long long` ein Fehler (dort bräuchte
  ein Wert zwei Register). Der Debugger von Asmonite zeigt die Werte ganz. Auf x64 bekommen die Operationen das
  Präfix `REX.W`, auf ARM64 das Bit `sf` (die `x`-Register); eine Bedingung wird erst 1 oder 0 (`test rax, rax` /
  `cmp x0, #0`). `longlong_test.c` prüft jede Operation gegen gcc; der Plan dazu steht in `plan_long_long.md`.
- **Funktionen:** müssen über ihrer Verwendung deklariert sein. Eine deklarierte Funktion ohne Rumpf in der Datei
  wird aus einer DLL importiert: aus kernel32.dll (stdcall), oder aus der DLL der letzten Zeile
  `#pragma import <datei> [cdecl]` darüber. `cdecl` (msvcrt.dll): Der Aufrufer räumt die Argumente ab; nur dort
  gibt es `...` (`int printf(char *format, ...);`). Ein C-Compiler ignoriert das unbekannte `#pragma`.
- **Fenster (alle vier Windows-Ziele):** Eine Funktion, die Windows aufruft (eine Fensterprozedur), steht mit
  `__stdcall`: `int __stdcall WndProc(unsigned hwnd, unsigned message, unsigned wparam, unsigned lparam) { ... }`.
  Auf x86 legt Windows die Argumente vom letzten zum ersten auf den Stack, die Funktion räumt sie selbst ab
  (`ret 16`); auf x64 kommen sie in rcx, rdx, r8, r9 (die Funktion legt sie in den Platz über der Rücksprungadresse,
  den Windows dafür lässt), sie gibt rbx zurück und den Wert mit Vorzeichen in rax; auf ARM64 kommen sie in
  x0 .. x7 und gehen vor dem Rahmen auf den Stack, der Wert mit Vorzeichen in x0; auf ARM32 in r0 .. r3, die
  Funktion legt sie mit `push {r0-r3}` unter die übrigen, gibt r5 zurück und räumt die 16 Bytes am Ende ab. Ihr Name
  allein ist
  ihre Adresse, ein `unsigned` (`wc.lpfnWndProc = WndProc;`); das Programm selbst ruft sie nicht auf (das geht über
  `CallWindowProcA`). `#pragma subsystem windows` macht die EXE zu einem Programm mit Fenstern: Windows startet es
  ohne Konsole. Beispiel: `examples\windows_intel\window.c` (Menü, Eingabezeile, Knopf, Label); `callback.c`
  prüft es (x86 und x64 hier, ARM32 mit `winarm_check.py` und ARM64 auf einem ARM-Rechner). Auf x64 und ARM64
  haben die Strukturen von Windows Felder mit 8 Bytes: Das Beispiel beschreibt `WNDCLASS` dort mit einem eigenen
  Wort für jede obere Hälfte (`#ifdef _WIN64`).
- **Windows on ARM mit 32 Bit:** `--target windows-arm` (oder `#pragma target windows-arm`) schreibt eine EXE für ARMNT
  (PE32) mit dem Thumb-Code der Picos. Windows on ARM legt sie an eine beliebige Stelle: Jedes Wort im Code, das eine
  Adresse hält, steht in den Basis-Relokationen, und der Lader setzt es um. Eine Funktion einer DLL wird nach der
  Arm-Konvention aufgerufen (r0 .. r3, die anderen auf dem Stack, sp ein Vielfaches von 8; `stdcall` und `cdecl` sind
  dort dasselbe). Jeder Sprung in einer Funktion ist ein `b.w` von Thumb-2 (ein `bl` hielte ein Debugger für einen
  Aufruf). Läuft auf Windows 10 on ARM (Windows 11 ab 24H2 führt keine ARM32-Programme mehr aus); `winarm_check.py`
  prüft es dort. Asmonite übersetzt mit *Project > Target > Windows on ARM (ARM32)* und debuggt die Programme über
  `asmodbg` auf dem ARM-Rechner (ssh, direkt oder dort selbst), im C-Quelltext wie die für ARM64.
- **Windows on ARM64:** `--target windows-arm64` (oder `#pragma target windows-arm64`) schreibt eine EXE für ARM64
  (PE32+). `int` und Zeiger bleiben 32 Bit: Die EXE sagt Windows nicht, dass sie Adressen über 2 GB verträgt, darum
  liegen Programm, Stack und Heap darunter. Die Argumente einer DLL-Funktion kommen in x0 .. x7 (ab dem neunten auf
  den Stack), mit Vorzeichen auf 64 Bit erweitert. Ein Wert auf dem Stack belegt 16 Bytes (sp bleibt ein Vielfaches
  von 16). Die Map nennt die Plätze relativ zum Anfang der EXE, weil Windows sie an eine beliebige Stelle legt.
- **Windows x64:** `--target windows-x64` (oder `#pragma target windows-x64`) schreibt eine EXE für x64 (PE32+), mit
  demselben Modell wie ARM64: `int` und Zeiger bleiben 32 Bit, Programm, Stack und Heap liegen unter 2 GB. Der Code
  ist der von x86, wo seine Bytes auf x64 dasselbe bedeuten; ein Wert auf dem Stack belegt 8 Bytes, globale
  Variablen, Strings und die Import-Tabelle werden relativ zu `rip` angesprochen. Die Argumente einer DLL-Funktion
  kommen nach der Konvention von Windows x64 in rcx, rdx, r8, r9 (ab dem fünften auf den Stack, darunter 32 Bytes
  Schattenraum, rsp beim Aufruf ein Vielfaches von 16), mit Vorzeichen auf 64 Bit erweitert. Die Map nennt die
  Plätze relativ zum Anfang der EXE.
- **Linux:** `--target linux-x86`, `linux-x64`, `linux-arm` und `linux-arm64` (oder `#pragma target ...`) schreiben ein
  ELF-Programm, das der dynamische Lader von Linux gegen die libc linkt. Eine Funktion ohne Rumpf kommt aus `libc.so.6`
  (`int printf(char *format, ...);` ohne `#pragma import`; eine andere Bibliothek mit `#pragma import libm.so.6`; eine
  `.dll` ist auf Linux ein Fehler); jede ist `cdecl`. Am Ende ruft der Start `exit` der libc auf, sodass gepufferte
  Ausgabe von `printf` auch in eine Datei oder Pipe geschrieben wird. `linux-x86` nimmt den Code von x86 (32 Bit; auf
  einem 64-Bit-Linux braucht es die 32-Bit-libc, bei Debian und Ubuntu `libc6:i386`), `linux-arm` den Thumb-Code der
  Picos (armhf, auf jedem Raspberry Pi ab dem Pi Zero; der Einsprung wechselt von ARM nach Thumb). `linux-x64` nimmt den
  Code von `windows-x64` in einem ELF mit 64 Bit, `linux-arm64` den von `windows-arm64`; `int` und Zeiger bleiben 32 Bit
  wie dort. Das Programm liegt fest ab 0x400000, der Start ruft `mallopt(M_MMAP_MAX, 0)`, sodass `malloc` jeden Block
  aus dem Heap hinter dem Programm nimmt (unter 2 GB, rund 1 GB Platz); der Stack und die libc liegen über 4 GB, cBelle
  nimmt aber nie die Adresse eines Locals. Die Aufrufe der libc folgen auf x64 der System-V-ABI (rdi, rsi, rdx, rcx, r8,
  r9, `al` = 0), auf ARM64 dem AAPCS64 (x0 .. x7, wie auf Windows). Eine Funktion, die einen Zeiger in die Daten der
  libc oder auf den Stack liefert (`getenv`, `strerror`), geht dort nicht. Die Konsolenfunktionen holt ein Programm mit
  `#include "console.c"` und `-I lib\linux -I lib`. Die Netzbeispiele laufen auf Linux noch nicht (es fehlen `wifi.c`
  und `tcp.c` für Linux). Asmonite startet (F9) und debuggt die Programme in WSL unter `qemu-x86_64`, `qemu-i386`,
  `qemu-aarch64` bzw. `qemu-arm` (`#pragma target linux-...` oder *Project > Target > Linux ... (in WSL)*); der
  Debugger spricht mit dem GDB-Stub von qemu, die Ausgabe kommt Zeile für Zeile während des Laufs (Plan und Stand:
  `plan_linux_debug.md`). cbelle selbst läuft auch auf Linux: `cbelle
  cbelle.c cbelle_linux --target linux-x86` (`linux-x64`, `linux-arm`, `linux-arm64`) ergibt ein cbelle, das sich dort
  Byte für Byte gleich übersetzt (`cbelle.c` hat einen Teil über kernel32.dll und einen über die libc, gewählt mit
  `#ifdef`). Auf ARM ist jeder Sprung in einer Funktion ein `bl` (±4 MB; ein `b` von Thumb-1 reicht nur ±2 KB).
- **Boards:** `#pragma target pico` (oder `pico2`, `esp32`, `esp32s3`, `esp32c3`, `esp32s31`, `windows-x86`,
  `windows-x64`, `windows-arm`, `windows-arm64`, `linux-x86`, `linux-x64`, `linux-arm`, `linux-arm64`; ebenso
  `--target`) nennt das System. Ein Board hat keine DLLs: `#pragma at <adresse>` über der Deklaration einer Funktion
  ohne Rumpf legt sie an diese Adresse (die Funktionen der Konsole des Pico: `#pragma at 0x20039E20` / `void
  put_char(int c);`). Die Adressen jedes Boards stehen in `lib\<board>\console.c`; ein Programm holt sie mit `#include
  "console.c"`.
- **`#define` mit Wert:** `#define PORT 23457`, `#define NAME "asmodbg"`, `#define MASK (A | B)`: Ab dort steht der
  Name für die Token seines Werts, wie in C (auch ohne Klammern: `#define N 1 + 2` macht `N * 3` zu 7). Ein Wert darf
  wieder einen Namen mit Wert enthalten; Strings hintereinander werden einer. Der Wert reicht bis zum Zeilenende
  oder zu `//`; ein `/* */` in der Zeile wird übersprungen. Keine Makros mit Parametern, kein `#undef`; dasselbe
  `#define` zweimal ist erlaubt, ein anderer Wert für denselben Namen ein Fehler. Kostet ein Programm nichts: Der
  Lexer setzt die Token ein, der erzeugte Code ist derselbe wie mit der Zahl oder dem String an ihrer Stelle.
- **`const` und `static`:** `const` wird überlesen (`const char *p`, `char *const p`, `(const char *)x`); in C
  verbietet es nur das Schreiben, cbelle prüft das nicht. `static` vor einer globalen Variablen oder Funktion wird
  überlesen (ein cBelle-Programm ist für C eine einzige Datei); in einer Funktion ist es ein Fehler, denn dort hieße
  es „behält seinen Wert“ (dafür eine globale Variable über der Funktion).
- **`typedef`** (oberste Ebene): `typedef unsigned DWORD, *LPDWORD;`, `typedef unsigned char BYTE;`,
  `typedef char *LPSTR;`, `typedef struct node NODE;`, `typedef struct node { ... } NODE;` und ohne Namen der
  `struct`: `typedef struct { int x, y; } POINT;` (die `struct` heißt dann `POINT`, in der Map wie im Debugger). Der
  Name steht überall, wo ein Typ stehen darf: Deklaration, Parameter, Rückgabetyp, Cast `(DWORD)x`, `sizeof(POINT)`
  (die ganze `struct`). Ein `typedef` auf einen anderen ist erlaubt (`typedef DWORD WORD32;`), dasselbe zweimal auch.
  Nicht da: `typedef` eines Arrays oder einer Funktion und Zeiger auf Zeiger (`LPSTR *p`). Der Debugger zeigt den
  echten Typ (`unsigned` statt `DWORD`). `unsigned char` ist dasselbe wie `char` (in cbelle ohne Vorzeichen).
- **Schalter:** `#define NAME` (ohne Wert), `#ifdef NAME`, `#ifndef NAME`, `#else`, `#endif`, auch verschachtelt.
  Eine Gruppe, die die Bedingung auslässt, wird nicht gelesen (auch ein `#include` oder `#pragma` darin nicht); ihre
  Zeilen zählen weiter. Ein `#ifdef` hat sein `#endif` in derselben Datei. cbelle
  definiert für das Ziel `__CBELLE__`, die Namen von gcc und clang für das System (`_WIN32`, `_WIN64`, `__linux__`,
  `__i386__`, `__x86_64__`, `__aarch64__`, `__arm__` für Linux auf ARM und die Picos, `__xtensa__`, `__riscv`) und
  `CBELLE_` mit dem Ziel in Großbuchstaben (`CBELLE_WINDOWS_X86`, `CBELLE_LINUX_ARM`, `CBELLE_PICO2`,
  `CBELLE_ESP32S3`). Ein `#pragma target` steht darum über dem ersten `#ifdef`.
- **Anweisungen:** Block, `if`/`else`, `while`, `do ... while`, `for` (Anfang und Schritt auch als Liste mit
  Kommas: `for (i = 0, j = n; i < j; i++, j--)`), `switch` mit `case` und `default`, `break`,
  `continue`, `return`, lokale Deklaration mit oder ohne Anfangswert, Zuweisung (`=`, `+=` usw., `++`, `--`) an
  Variable, Element `p[i]`, Feld `p->f` oder `*p` (auch `(*p)++`), Aufruf.
- **Ausdrücke:** `?:`, `|| && | ^ & == != < <= > >= << >> + - * / %`, unär `- ~ ! & *`, Casts `(int)`, `(unsigned)`,
  `(char *)`, `(int *)`, `(unsigned *)`, `(struct name *)`, Aufruf, Index, Feld (`.`, `->`), `sizeof(typ)`,
  `sizeof x`, Zahlen (dezimal, hex), `'c'`, `"text"`. `*p` ist dasselbe wie `p[0]`, auch im erzeugten Code (bei
  `struct name *` ein Fehler: dort `p->feld`; `*p++` ein Fehler, weil `++` eine Anweisung ist). Strings
  hintereinander sind ein String wie in C (`"abc"` `"def"`, auch über Zeilen und mit Kommentaren dazwischen); ein `\`
  am Zeilenende im String wird abgelehnt (C würde die Zeilen verbinden).
- **Zeiger:** `p + n`, `p - n`, `p += n`, `p++` gehen um Elemente weiter (bei `int *` je 4 Bytes, bei
  `struct name *` die Größe der `struct`, bei `char *` 1); `p - q` gleichen Typs ist die Zahl der Elemente dazwischen;
  `<`, `==` usw. vergleichen zwei Zeiger gleichen Typs.
- **`sizeof x`:** die Größe einer Variablen und ihrer Kette wie in C: ein ganzes Array (`char text[80]`: 80,
  `int a[10]`: 40, auch ein Array in einer `struct`), ein Element (`sizeof p[0]`, `sizeof *p`), ein Feld
  (`sizeof p->name`), eine `struct` über ihren Zeiger. Der Ausdruck wird nicht gerechnet und erzeugt keinen Code.
- **Nicht enthalten:** Präprozessor (außer `#include`, `#define`, den Schaltern und `#pragma import`, `target`, `at`,
  `subsystem`; kein Makro mit Parametern, kein `#undef`, kein `#if` und `#elif`), `typedef` eines Arrays oder einer
  Funktion, `static` in einer Funktion, `goto`, Komma-Operator (außer im `for`), `sizeof` einer Rechnung (`sizeof(a + 1)`), Gleitkomma, `&` einer
  Variablen, lokale Arrays und `struct`-Variablen, eine `struct` als Wert (kopieren, übergeben, zurückgeben), ein
  Feld aus einem `char`, initialisierte Arrays, Zuweisung als Ausdruck.
- **Strenger als C:**
  - `int` und `unsigned` mischen sich nur mit Cast, ebenso `long long` mit `int`, `unsigned` oder `unsigned long
    long`. `long` allein ist ein Fehler (es hat auf Windows 32, auf Linux 64 Bit): `int` oder `long long`.
  - Ein Local darf keinen Namen der obersten Ebene und keinen eines noch lebenden Locals tragen.
  - Zeigerarithmetik nur mit dem Zeiger vorn und einem `int`: `p + n`, `p - n`, `p += n`, `p++`, `p - q` (gleicher
    Typ); `n + p` und `p + u` mit einem `unsigned u` sind Fehler.
  - `?:` will auf beiden Seiten einen Typ (eine Zahl passt zu `int` und `unsigned`, `0` zu einem Zeiger). Eine Zahl
    links vom `:` neben einem `long long` rechts braucht einen Cast (`c ? (long long)1 : x`).
  - Ein Index ist ein `int`, auch bei einem `long long` (`p[(int)i]`); `switch` nimmt kein `long long`.
  - Eine `struct` steht über ihrer Verwendung (ein Feld darf auf die eigene `struct` zeigen).
  - Dezimalzahlen über 2147483647 (auf den 64-Bit-Zielen: über 9223372036854775807 ohne `ULL`) und Zahlen mit
    führender 0 (oktal) werden abgelehnt.
  - Hex-Zahlen ab `0x80000000` haben wie in C den Typ `unsigned`, ebenso eine Zahl mit `u` oder `U` dahinter
    (`0xCCu`, `3000000000u`; auf den 64-Bit-Zielen ist eine solche Zahl über 32 Bit ein `unsigned long long`).
    `UL` geht nicht (`long` gibt es nicht).
  - Escapes nur `\n \r \t \0 \\ \' \"` und `\x` mit genau zwei Hex-Ziffern; kein Oktal (`\0` mit einer Ziffer
    dahinter ist ein Fehler).

## Aufbau von cbelle.c

Die Abschnitte in der Reihenfolge der Datei (jeder beginnt mit `// ---------- name ----------`):

| Abschnitt | Inhalt |
|---|---|
| the system | Konsole, Dateien, Speicher, Kommandozeile, Ende (`sys_…`): über kernel32.dll, mit `#ifdef` für cbelle auf Linux über die libc (`open`, `read`, `mmap`, `/proc/self/cmdline`) |
| text | Hilfen für Texte und Zahlen |
| output | Konsole, `fail`, `file_error`, Speicher der Tabellen (`grow_bytes`, `ensure_room…`) |
| tokens | Token (`toks`), Meldungen (`msg_…`, `err_…`) |
| structs | Die `struct` des Programms (`sdefs`, `fdefs`) |
| command line | Argumente, Quelldatei lesen |
| lexer | Quelltext zu Tokens |
| symbols | Erster Durchlauf: oberste Ebene in die Symboltabelle; Konstantenausdrücke |
| bytes | Code, Labels, Fixups |
| operations | Die Befehle, die der Parser anfordert (`emit_…`), je Ziel: Thumb-1, Xtensa, RISC-V, A64, x86 |
| the map | Map-Text, Zeilenmarken |
| expressions | Zweiter Durchlauf: Ausdrücke, Wert in `eax` (Thumb-1 r0, Xtensa a2, RISC-V a0, A64 x0), Rückgabe ist der Typ |
| statements | Deklaration, Zuweisung, `if`, `while`, `do`, `for`, `switch`, `return` |
| functions | Funktion mit Rahmen, zweiter Durchlauf |
| the file | Layout (PE, PE32+, ELF mit 32 und 64 Bit, das Abbild eines Boards), Fixups eintragen, Map der Globalen, Dateien schreiben |
| main | Ablauf |

Entwurfsentscheidungen, die man kennen muss:

- **Wachsende Tabellen ohne Kapazitätsvariable.** `ensure_room_int(p, n)`, `ensure_room_byte(p, n)` und
  `ensure_room(p, n, size)` vergrößern genau dann auf `2n + 1` Einträge, wenn `n` 0 oder eine Zweierpotenz ist.
  Voraussetzung: Eine Tabelle wächst immer nur um ein Element. Zurücksetzen der Länge (auf 0 oder einen früheren Wert)
  ist erlaubt.
- **Tabellen aus `struct`.** Jede Tabelle ist ein Array von Records: Token (`toks[k].kind`), Symbole
  (`syms[s].offset`), Locals, Fixups, Literale, Strings, Importe und so weiter, 14 Tabellen; jede wächst mit einer
  Zeile: `syms = (struct sym *)ensure_room((char *)syms, s, sizeof(struct sym));`. Bis zur Version 0.19.0 waren es
  44 parallele Tabellen (`sym_kind[s]`), weil die Sprache kein `struct` kannte.
- **Stackmaschine.** Jeder Ausdruck lässt seinen Wert in `eax`; ein wartender linker Operand liegt auf dem Stack.
  Kein Optimierer, nur Kurzformen, die Code zurücknehmen (nie über eine Marke hinweg): Eine Zahl oder eine Variable
  allein als rechter Operand wird direkt genommen (`add eax, 5`, auf x86 und x64 `cmp eax, [x]`, auf Thumb, RISC-V
  und Xtensa die Variable gleich ins zweite Register: `emit_var_second`); ein Vergleich in
  einer Bedingung springt nach seinen Flags; `/` und `%` durch eine Zweierpotenz schieben; auf x86 und x64 ist 0
  `xor eax, eax`, und `x++`, `x += n` einer Variablen sind ein Befehl im Speicher (`operate_in_memory`).
- **Aufrufkonvention.** Argumente werden von links nach rechts gepusht. Eigene Funktionen: Aufrufer räumt ab.
  DLL-Funktionen: Argumente werden vor dem Aufruf auf dem Stack umgedreht, dann `call [slot]`. Auf den anderen
  Zielen holt eine eigene Routine sie vom Stack in die Register, die das System verlangt: `x64_call` (Windows x64),
  `sysv_call` (Linux auf x64), `a64_call` (ARM64, Windows und Linux), `thumb_libc_call` (Linux auf ARM), `elf_call`
  (Linux auf x86: `esp` ein Vielfaches von 16).
- **Funktionsrahmen.** `push ebp; mov ebp, esp; sub esp, imm32`. Der Wert wird am Funktionsende mit `patch_word`
  eingetragen. (aBelle verschiebt stattdessen den Rumpf.)
- **Arrays zerfallen zu Zeigern.** Ein Arrayname ergibt die Adresse des ersten Elements mit Typ `int *` oder
  `char *`. Es gibt nur einen Weg für den Indexzugriff (`index_of`, `emit_element_load/peek/store`).
- **Blockgültigkeit.** Ein Local wird am Blockende über `local_live` unsichtbar. Ein Local mit demselben Namen und
  Typ, das ein früherer Block derselben Funktion hatte, bekommt dessen Slot wieder (`reuse_local_slot`); die Map nennt es
  nur einmal (`local_already_in_map`), sodass der Debugger immer den richtigen Wert zeigt. Andere Slots werden nicht
  wiederverwendet.
- **`for`.** Code: Init, Sprung zur Bedingung, Schritt, Bedingung, Rumpf, Sprung zurück zum Schritt. Die Tokens der
  Bedingung werden dafür zweimal gelesen (übersprungen, nach dem Schritt übersetzt). So springt die Schleife je
  Runde nur einmal zurück, und der Debugger von Asmonite (er hält bei jedem Rücksprung) hält einmal in der Zeile des
  `for`.
- **Deklaration vor Verwendung.** `sym_name[s]` ist das Token der ersten Deklaration; `lookup_declared` meldet einen Fehler,
  wenn es hinter der Verwendung liegt.
- **Importe.** Alle Funktionen ohne Rumpf, aus kernel32.dll oder der DLL (auf Linux: der Bibliothek) der Zeile
  `#pragma import` darüber, dazu die Funktion, die der Start am Ende aufruft (`ExitProcess`, auf Linux `exit` der
  libc) und auf Linux mit 64 Bit `mallopt` (der Start hält damit `malloc` unter 2 GB). Ein ELF hat für jeden Import
  einen Platz, den der dynamische Lader füllt (`GLOB_DAT`); der Code ruft über den Platz auf wie auf Windows, ohne
  Relokationen im Code.
- **`.data`.** 4 Nullbytes, Globale, Zeichenketten; dahinter nur im Speicher (Null): `int`-Arrays, `char`-Arrays.

## Was geprüft ist

Alles Folgende leistet `./check.sh` auf einem System mit gcc:

1. gcc übersetzt `cbelle.c` ohne Warnung (mit `-Dmain=cbelle_main` und `boot.c` als Stufe A).
2. Stufe A übersetzt `cbelle.c` zu einer EXE (Stufe B).
3. Die EXE übersetzt im Emulator `cbelle.c` erneut (Stufe C), deren Ergebnis noch einmal (Stufe D). B, C und D sind
   Byte für Byte gleich, die Map ebenso.
4. `test.c` liefert mit gcc und mit cbelle dieselbe Ausgabe (161 Zeilen, seit `typedef`) und
   denselben Exit-Code (42).
5. Die abgelegte `cbelle.exe` stimmt mit dem Ergebnis überein.
6. bis 9.: `test.c` für ARM64 im Emulator, x64 (gleiche Bytes von Stufe A und im Emulator), die Programme für
   linux-x86, linux-x64, linux-arm und linux-arm64 laufen (x86 und x64 direkt, ARM in `qemu-arm`, ARM64 in
   `qemu-aarch64`).
10. cbelle für Linux (x86 und x64 direkt, ARM in `qemu-arm`, ARM64 in `qemu-aarch64`) übersetzt sich selbst Byte
    für Byte gleich, `cbelle.c` für Windows zur EXE und Map von Stufe B und `console_test.c` mit `-I`-Ordnern ohne
    `/` am Ende wie Stufe A.

Zusätzlich von Hand geprüft: gleiche EXE bei Stufe A mit gcc `-O2` und mit clang; gleiche EXE bei Quelltext mit
CRLF-Zeilenenden; 28 fehlerhafte Programme ergeben je eine Meldung `datei(zeile): text` mit Exit-Code 1.

## Geprüft auf Windows und im Debugger (2026-11-27)

- **Echtes Windows:** Stufe A mit clang (llvm-mingw, x86_64) ergibt Byte für Byte die abgelegte
  `cbelle.exe`; auf Windows übersetzt sie sich selbst gleich (0,24 s), `test.c` gleich wie clang (114 Zeilen, 42),
  Fehlerfälle wie beschrieben. `check.cmd` prüft das auf Windows (mit `set CC=...` auch Stufe A).
- **Befund:** clang meldet mit `-pedantic` 20 Mal `-Wstrict-prototypes` (`int f()` ohne `void`); gcc nicht.
- **Map im Debugger:** `dbg\cbelledbg.dpr` führt `dbg\demo.c` mit dem Debugger von Asmonite
  (`TWin32Debugger`, `CcMap`): Breakpoints, Schritte, Parameter, Locals, Globale, `char[n]`, `int[n]`, `char *` und
  `int *` (als `u32`: die Adresse), 29 von 29. Die Typen in der Map sind die von aBelle; Asmonite zeigt sie. Eine
  eigene Zeile für die `}` am Ende fehlt wie bei aBelle; F8 über `return` geht sauber zur aufrufenden Zeile.
- **Geändert:** `for` (siehe oben, vorher hielt F8 zweimal in der Zeile des `for`) und gleiche Locals in einem Slot
  (vorher zeigte der Debugger beim zweiten `int k` einer Funktion den Wert des ersten). Fixpunkt, clang-Stufe A und
  `check.cmd` grün; `cbelle.exe`/`cbelle.map` neu.
- **Offen, nur falls Asmonite cbelle selbst aufruft:** Asmonite erkennt Meldungen im Format `datei:12: error: text`
  (asmonite_cc); cbelle schreibt `datei(12): text`. Die Aufrufzeile ist dieselbe.

## Nach dem Review (2026-11-27)

cBelle ist jetzt eigenständig (Entscheidung des Nutzers): Die Namen sollen sprechen, der Bezug zu `abelle.abel`
zählt nicht mehr. Geändert, mit Fixpunkt, clang-Stufe A, `check.cmd` und Debugger-Test (29/29):

- **Zwei Fehler gegen Regel 3:** `"\012"` las cbelle als `\0`, `1`, `2` (in C ein Zeichen, 10), `"\x41B"` nahm es
  an (in C ein Fehler). Jetzt beides eine Meldung; `check.cmd` prüft es.
- **Namen:** `read_u32`, `decimal_text`, `ensure_room_byte`/`ensure_room_int`, `emit_u32`, `emit_hex_bytes`,
  `emit_mem_ebp`/`emit_mem_esp`/`emit_mem_global`, `simple_statement`, `paren_condition`, `lookup_declared`,
  `reuse_local_slot`, `local_already_in_map`, `skip_braced_block`, `ends_argument`.
- **Lesbarer:** `parse_type` mit frühem `return`, `logical` ohne `JUMP_ZERO + is_or`, Kommentare an der zweiten
  Lesung der Bedingung im `for` und am Tausch in `emit_call`, `emit_mem_esp` prüft `off >= 0`.
- **Bewusst gelassen:** `simple_statement` nicht aufgeteilt (den Ort links vom `=` liefert seit `struct` die Kette
  `postfix`, wie rechts davon; ein eigener „LValue“ bräuchte globale Variablen), keine benannten PE-Offsets (jede
  Zeile ist kommentiert), kein Hash für die Symbole (Selbstübersetzung 0,24 s). Vorschläge mit `?:` gehen nicht:
  cbelle kennt `?:` nicht (Regel 5).

## Zweite Bewertung und Fehlerfälle (2026-11-27)

Die Bewertung `analyse_und_bewertung_von_cbelle_c.md` am Code geprüft: Ihre „Risiken“ sind fast alle keine (ein
`return` mit eigenem Ausgang ist 4 Bytes, kürzer als ein Sprung; 0 als „kein Slot“ ist sicher, weil Slots negativ
sind; die Adressen bleiben weit unter 2 GB; Dateinamen unter Windows haben kein `"`). Umgesetzt:

- Ein Kommentar ohne Ende: Die Prüfung auf das Dateiende steht jetzt vor dem Lesen der Zeichen.
- **`errors\`**: 36 fehlerhafte Programme, je mit der erwarteten Meldung in der letzten Zeile
  (`// expect: (Zeile): Meldung`); `errors\run.ps1` prüft Exit-Code 1, die Meldung und dass keine EXE entsteht.
  `check.cmd` führt das als Schritt 4 aus. Gegenprobe: Die Fassung vor dem Review fällt bei genau den drei Fällen
  durch, die sich seitdem geändert haben. `check.sh` (Linux) prüft die Fehlerfälle noch nicht.
- Meldung „f returns a int“ verbessert zu „f returns a value (int): return x;“.

## Andere DLLs: `#pragma import` (2026-11-27)

Entschieden mit dem Nutzer: Pragma statt eigener Syntax (die Quelle bleibt C), als Block wie `extern "x.dll":` in
aBelle, das Wort `import` (beschreibt die Wirkung, passt auch zu einem späteren `.so`), `...` gleich mit.

```c
#pragma import msvcrt.dll cdecl
int printf(char *format, ...);
#pragma import user32.dll
char *CharUpperA(char *text);
```

- **Lexer:** `lex_pragma` nimmt nur `#pragma import <datei> [cdecl]` am Zeilenanfang (Token `TK_PRAGMA`, Wert 1
  bei `cdecl`); jede andere `#`-Zeile bleibt ein Fehler. `...` ist ein Operator.
- **Symbole:** `sym_dll` (das Pragma-Token, -1 kernel32.dll; „KERNEL32.DLL“ zählt als kernel32), `sym_cdecl`,
  `sym_varargs`. Zwei Prototypen derselben Funktion müssen dieselbe DLL haben; hat eine Deklaration einen Rumpf,
  zählt die DLL nicht (eine eigene Funktion darf unter einem Pragma deklariert sein).
- **Aufruf:** Die Argumente werden wie bisher umgedreht; nach einer `cdecl`-Funktion `add esp, 4n`. Hinter den
  festen Parametern nimmt `...` jedes `int`, `unsigned` und jeden Zeiger (4 Bytes, wie in C).
- **`.idata`:** ein Deskriptor je DLL, kernel32.dll immer zuerst (für `ExitProcess`); in Lookup- und Adresstabelle
  die Slots jeder DLL mit einer 0 dahinter (Import i hat Slot i + Nummer seiner DLL). Mit nur kernel32 entsteht
  dieselbe Tabelle wie vorher: alle bisherigen Programme sind Byte für Byte gleich.
- **Geprüft:** `imports.c` (printf, sprintf, strlen, fflush aus msvcrt, CharUpperA aus user32, GetTickCount);
  `llvm-objdump -p` zeigt die drei DLLs; 300 000 Aufrufe von `sprintf` und `CharUpperA` in einer Schleife ohne
  Stapelüberlauf (der Stapel bleibt ausgeglichen); 16 neue Fehlerfälle (52 insgesamt).
- **Dabei gefunden (gegen Regel 3):** Eine Zahl ging überall hin, wo ein Zeiger erwartet wird (`char *p = 5;`,
  `printf(5)`). Jetzt nimmt ein Zeiger nur `0` (`expr_is_zero`: der Ausdruck ist die Zahl 0 allein; ein globaler
  Zeiger einen konstanten Ausdruck mit dem Wert 0), wie C.

## `#include` (2026-11-28)

`#include "datei.c"` setzt den Text der Datei an die Stelle der Zeile, wie C. Gesucht wird neben der Datei mit der
Zeile, dann in den Ordnern von `-I <ordner>` (Kommandozeile, wie bei gcc; Asmonite gibt `cBelle\lib` mit, sobald es
ihn gibt). Anders als aBelle bindet cBelle eine Datei nicht still nur einmal ein: Ein zweites Mal ist ein Fehler,
denn C hätte ihre Definitionen doppelt. Nur auf oberster Ebene (sonst hätte eine Funktion Zeilen zweier Dateien,
die Map nennt aber eine Datei je Funktion); `#include <...>` ist ein Fehler (keine System-Header).

- **Umsetzung:** Alle Dateien liegen hintereinander in `source`, je mit 4 Null-Bytes dahinter (`read_into_source`);
  `lex_file` lext eine Datei und bei `#include` die neue rekursiv an dieser Stelle. Ein Platz ist „Datei shl 20 +
  Zeile“ (`LINE_BITS`), wie in aBelle: `fail` nennt die richtige Datei, die Map hat `file N name` und `in N` vor den
  Funktionen einer anderen Datei, die Zeilen ohne die Dateibits.
- **Geprüft:** `includes.c` (Ausgabe `42 15 7`, die Map nennt drei Dateien); 8 neue Fehlerfälle (60 insgesamt),
  darunter ein Fehler in einer eingebundenen Datei, der deren Namen und Zeile nennt; Fixpunkt, clang-Stufe A.

## Erzeugter Code: Vergleiche als Sprung, kurzes `add esp` (2026-11-27)

Aus dem Vergleich mit aBelle bei `printf` (der Aufruf selbst ist in beiden Befehl für Befehl gleich):

- **Vergleich als Bedingung:** Ein Vergleich direkt vor dem bedingten Sprung von `if`, `while` und `for` springt jetzt
  mit den Flags seines `cmp` (`emit_jump_unless`): `cmp eax, ecx; j<nicht cc>` statt `cmp; set<cc>; movzx; test;
  jz`. `emit_compare` merkt sich sein Ende und seinen Bedingungscode; nur wenn danach nichts erzeugt wurde und keine
  Sprungmarke dort liegt, werden die 6 Bytes von `set<cc>`/`movzx` zurückgenommen (bei `a < b && c < d` nicht).
- **`add esp, n`** nach Aufrufen bis 127 in 3 statt 6 Bytes (`emit_add_esp`).
- **Größe:** `cbelle.exe` 54 272 → 50 688 Bytes (−6,6 %), `test.exe` 9 728 → 8 704 Bytes.
- **Laufzeit** (abwechselnd, 7 Läufe, Bestwert): `fib(35)` aBelle 160, cBelle vorher 157, jetzt 145 ms; Schleife
  mit 100 Mio. Runden und `if (i % 3 == 0)` aBelle 563, cBelle vorher 622, jetzt 574 ms; 1 Mio. `sprintf` gleich
  (die Zeit steckt in msvcrt). Die Selbstübersetzung bleibt gleich (≈ 27 ms Bestwert, aBelle ≈ 42 ms).
- Geprüft: Fixpunkt, clang-Stufe A, `test.c` gleich wie clang, `check.cmd` (52 Fehlerfälle, `imports.c`), der
  Debugger-Test 29/29 (die Schritte durch die Schleifen stimmen weiter).
- **Danach: Vergleich mit einer Zahl.** Ist der rechte Operand eines Vergleichs eine Zahl allein (`push eax; mov eax,
  n` direkt hintereinander, keine Sprungmarke dazwischen: `parse_binary_level` merkt sich den Platz des `push`,
  `emit_number` den der Zahl), werden beide zurückgenommen und `cmp eax, n` geschrieben (bis 127 in 3 Bytes, sonst
  5). `if (n < 2)` ist damit `mov eax, [ebp+8]; cmp eax, 2; jge`: 3 Befehle statt 9. `cbelle.exe` 50 688 → 48 640
  Bytes. Laufzeit (abwechselnd, Bestwert, der Rechner war diesmal langsamer): `fib(35)` aBelle 177, cBelle vorher
  171, jetzt 151 ms; die Schleife aBelle 611, vorher 587, jetzt 503 ms.
- **Danach: Rahmen und Rechnen mit einer Zahl.**
  - `sub esp`: Die Größe der Locals ist erst am Ende der Funktion bekannt. `type_words_in_body` zählt vorher die
    Wörter `int`, `unsigned`, `char` im Rumpf (jede Deklaration hat eins, ein Cast auch: eine obere Grenze) und die
    Kommas zwischen den Deklaratoren einer Deklaration (`int a, b;`; nicht die in Klammern). Keins:
    kein `sub esp`; bis 31: `sub esp, n8` (3 Bytes); sonst wie bisher 6 Bytes. `patch_frame` trägt die Größe ein;
    mehr Locals als die Grenze wäre ein Fehler von cbelle und wird gemeldet.
  - `+ - & | ^ << >> *` mit einer Zahl allein rechts (wie beim Vergleich, auch bei `x += n`): `add eax, n`,
    `shl eax, n`, `imul eax, eax, n` … (`emit_operator_number`; 8 Bits bis 127, sonst die kurzen eax-Formen mit 32).
    `/` und `%` brauchen ein Register und bleiben.
  - Ergebnis: `test.exe` 8 704 → 8 192 Bytes, `.text` von `cbelle.exe` 42 508 → 42 323 Bytes (der Compiler rechnet
    selten mit Zahlen); `fib(35)` 154 → 141 ms (aBelle 170; der Rechner schwankte stark).
- **Danach: `/` und `%` mit einer Zahl** (`emit_divide_number`). Eine Zweierpotenz ohne Division: ohne Vorzeichen
  `shr` und `and`; mit Vorzeichen dieselben nach einem Ausgleich von 2^k − 1 für negative Werte (`mov edx, eax; sar
  edx, 31; shr edx, 32 − k; add eax, edx`), denn C rundet zur Null hin (−7 / 2 ist −3). `/ 1` erzeugt nichts, `% 1`
  ist 0. Jede andere Zahl kommt direkt nach `ecx` (`mov ecx, n`), dann die Division wie bisher. `test.c` hat dafür
  zwei Prüfsummen über viele Werte (0, ±7, 8, −9, die Grenzen von `int`, −1025, jeweils auch +1) und Teiler (1, 2, 8,
  1024, 3, 10, −4, 2^30; ohne Vorzeichen auch 0x80000000): gleich wie clang und wie der alte Weg; 116 statt 114
  Zeilen. Die Schleife mit `i % 3` 706 → 588 ms (aBelle 870 in derselben, langsamen Messung).
- **Nicht gemacht:** `/` und `%` durch andere Zahlen als Multiplikation mit einer „magischen Zahl“ (ganz ohne
  Division); dafür müsste cbelle beim Übersetzen mit 64 Bit rechnen.

## Vergleich mit aBelle (2026-11-27)

Beide in der Fassung für Windows x86: `abelle\compiler\abelle.abel` mit `bin\abelle.exe`, `cBelle\cbelle.c` mit
`cbelle.exe`.

| | aBelle | cBelle |
|---|---|---|
| Zeilen gesamt (davon Code) | 2800 (2217) | 2257 (1810), −19 % |
| Bytes der Quelle | 102 527 | 75 777, −26 % |
| Tokens ohne Kommentare | 16 166 | 14 343, −11 % |
| Funktionen | 215 | 171 |
| Größe des Compilers | 70 144 Bytes | 48 640 Bytes, −31 % |
| Kleines Programm (`fib`) | 2 048 Bytes | 2 048 Bytes |
| Selbstübersetzung mit Map, Median | 48–55 ms | 35–39 ms |
| davon reine Arbeit (Bestwert minus Programmstart von etwa 11–13 ms) | ≈ 25 ms | ≈ 16 ms |
| pro 1000 Tokens | ≈ 1,6 ms | ≈ 1,2 ms |
| Laufzeit von `fib(35)` (Bestwert aus 5) | 196 ms | 236 ms |

Gemessen mit Python, beide Compiler abwechselnd, 2 × 40 Läufe; ein leeres Programm als Maß für den Programmstart.
Ein erster Lauf in festen Blöcken (erst der eine Compiler, dann der andere) zeigte das Gegenteil: Die Zeiten
schwanken auf diesem Rechner stark, nur abwechselnde Läufe sind vergleichbar.

- cBelle übersetzt etwa ein Drittel schneller, auch pro Token. Die Suche nach Symbolen ist in beiden gleich
  (linear); vermutlich kosten in aBelle die wachsenden Felder der Laufzeitbibliothek mehr. Nicht im Einzelnen
  untersucht.
- Laufzeit von `fib(35)`: Die Werte 196/236 ms oben kamen aus der Bash (verrauscht). Abwechselnd gemessen (siehe
  „Erzeugter Code“ unten) waren aBelle und cBelle gleichauf; seit den Vergleichen als Sprung ist cBelle etwas vorn.
- Der Vergleich ist nicht ganz gleich: aBelle kann mehr (wachsende Felder mit `len`/`append`, `include`, Importe aus
  beliebigen DLLs, `at` für Register, Fassungen für sieben Ziele). Ein Teil des Größenunterschieds ist fehlender
  Umfang, nicht nur kürzerer Code.

## Was die erste Fassung nicht geprüft hatte (inzwischen erledigt)

- **Echtes Windows.** Die EXE lief bisher nur in `x86emu`. Der Emulator kennt ausschließlich die Befehle, die
  cbelle erzeugt, und hat einen eigenen PE-Lader. Die Header sind aus dem Layout von `abelle.abel` übernommen
  (jetzt mit genau einer DLL), und `objdump -p` liest die Datei korrekt. Der Windows-Lader hat sie noch nicht
  gesehen.
- **Die Map im Debugger.** Das Format ist nur aus dem bekannt, was `abelle.abel` schreibt. Die Beschreibung in
  `cc\README.md` („The map file") lag nicht vor.

## Was noch offen ist

Erledigt sind die Prüfung auf Windows (`check.cmd`), die Map im Debugger von Asmonite (`dbg\`), der Platz im
Repository (dieser Ordner), andere DLLs (`#pragma import`) und die Einbindung in die Testausführung des
Repositorys: `python src\tests\run_tests.py cbelle` führt `check.cmd` aus (mit clang aus `tools\llvm-mingw` auch
Stufe A), und jeder volle Testlauf, also auch der vor einem Release, tut es mit. Der Debugger-Test in `dbg\` läuft
dort nicht mit (er baut mit Delphi in diesem Ordner); ihn startet `dbg\c.bat` von Hand. Offen, jede Erweiterung nach den fünf Regeln oben
und mit dem Maßstab: den Compiler kürzer oder klarer machen oder fast nichts kosten.

- **Die Boards (2026-11-28 bis 2026-11-29, erledigt):** vier weitere Back-Ends in `cbelle.c`, keine Kopie des
  Compilers; die Ausgabe hat jeweils das Format von aBelle für das Board, sodass Starten (F9) und Debuggen in
  Asmonite sie schon kannten.
  - **Pico und Pico 2** (Thumb-1, `--target pico`, `pico2`): das Abbild für den RAM ab 0x20000000 und die Map,
    Locals an r7. `board_test.c` gibt auf dem Board dieselben 35 Zeilen aus wie auf Windows.
  - **ESP32 und ESP32-S3** (Xtensa, `--target esp32`, `esp32s3`), derselbe Code wie `abelle_esp32`: der Wert in a2,
    der Rahmen in a15, `call0`, die Literale einer Funktion vor ihr, die Funktionen der Konsole mit `callx8`, die
    Division mit `quos` und `rems`; der Code für den IRAM, die Daten für den DRAM, die Map mit zwei Zeilen `load`.
    Auf dem Board geprüft: `board_test`, `hello`, `bench`, die Tests von SHA-256, ChaCha20, X25519 und TLS sowie
    `dhcp`, `dns`, `ntp` und `ping` (WLAN, Netz).
  - **ESP32-C3 und ESP32-S31** (RISC-V RV32IM, `--target esp32c3`, `esp32s31`), wie `abelle_riscv`: der Wert in
    a0, der Rahmen in s0, die Division mit `div`/`rem`, die Funktionen der Konsole nach der RISC-V-ABI.
  - In der IDE: Asmonite übersetzt ein `.c` mit `#pragma target <board>` für dieses Board, startet und debuggt es
    (F7, F8, Breakpoints, Variablen und `struct` unter der Maus).
- **Windows on ARM mit 32 Bit (2026-12-04, erledigt):** `--target windows-arm`, kein neues Back-End: der Thumb-Code von
  `linux-arm` in einer PE32 für ARMNT mit Basis-Relokationen. Auf dem Rechner `winarm` (Windows 10 on ARM) geprüft: die
  Testprogramme, die Tests der Bibliotheken, die Beispiele, und cbelle für ARM übersetzt sich dort Byte für Byte gleich.
  Asmonite startet und debuggt sie über `asmodbg` (*Project > Target > Windows on ARM (ARM32)*); `dbg\cbelledbgarm`
  prüft das mit `demo.c` (28 Prüfungen über ssh).
- **Windows on ARM64 (2026-12-02, erledigt):** das fünfte Back-End (A64, `--target windows-arm64`, PE32+); `int`
  und Zeiger bleiben 32 Bit. `a64_emu.py` lässt die Programme ohne ARM-Rechner laufen; Asmonite startet und
  debuggt sie auf einem Rechner mit Windows on ARM (über `asmodbg64`).
- **Windows x64 (2026-12-04, erledigt):** `--target windows-x64` nach `plan_x64.md`, kein eigenes Back-End: der
  Code von x86 mit den Änderungen für 64 Bit (8 Bytes je Wert auf dem Stack, `rip`-relative Adressen, `rbp`/`rsp`
  mit REX.W, die Aufrufkonvention von Windows x64 für DLL-Funktionen); `int` und Zeiger bleiben 32 Bit. Die
  Programme laufen direkt auf einem PC mit Windows x64; `check.cmd` lässt die Testprogramme, die Beispiele und die
  Tests der Bibliotheken für x64 laufen, das x64-`cbelle.exe` übersetzt sich selbst. Asmonite übersetzt mit *Project
  > Target > Windows (x64)* und debuggt sie über `asmodbgx64`.
- **Linux (2026-12-04, erledigt):** `--target linux-x86` und `linux-arm`, ELF-Programme, dynamisch gegen die libc
  gelinkt (Vorbild war der ELF-Writer von `cc\`, neu geschrieben, ohne Relokationen im Code: `call [platz]` wie auf
  Windows, eine Relokation `GLOB_DAT` je Platz). `lib\linux\console.c` gibt die Konsolenfunktionen über die libc.
  `check.sh` lässt die Testprogramme, die Tests der Bibliotheken und Beispiele unter Linux laufen (x86 direkt, ARM in
  `qemu-arm`), `check.cmd` übersetzt sie. Auch im QEMU-Gast (Raspberry Pi OS, ARMv6) geprüft. cbelle läuft selbst
  auf Linux (seit den Schaltern: `cbelle.c` hat einen Teil über kernel32.dll und einen über die libc) und übersetzt
  sich dort Byte für Byte gleich, auf x86 in 0,3 s, auf ARM in `qemu-arm` in 2 s; auf ARM ist darum jeder Sprung
  in einer Funktion ein `bl` (±4 MB; ein `b` von Thumb-1 reicht nur ±2 KB, Funktionen von `cbelle.c` sind länger).
  `linux-x64` und `linux-arm64` nach dem Versuch in `plan_x64.md` (32-Bit-Zeiger tragen): die Programme laufen direkt
  in WSL bzw. in `qemu-aarch64`, cbelle übersetzt sich dort selbst (x64 in 0,13 s, ARM64 in 0,5 s). Auf ARM64 fragt
  cbelle `mmap` nach einer Stelle unter 2 GB (es gibt kein `MAP_32BIT`). Nicht auf einem echten ARM64-Linux geprüft.
  Offen: Debuggen in Asmonite, die Netzbeispiele.
- **`check.sh` (Linux)** prüft die Fehlerfälle in `errors\` und `imports.c` nicht; beides läuft nur auf Windows.
- **clang:** `-pedantic` meldet `-Wstrict-prototypes` für `int f()` ohne `void` (gcc nicht).
- **Erzeugter Code:** `/` und `%` durch andere Zahlen als Zweierpotenzen als Multiplikation mit einer „magischen
  Zahl“ (braucht 64-Bit-Rechnung beim Übersetzen); einfache Variablen direkt nach `ecx` statt über den Stapel.
- **Weitere Ziele** über die Naht zum Back-End (Abschnitte „operations“ und „the file“).
  Reine Parser-Erweiterungen fallen einmal an, neue Befehle je Ziel.
- **Sprachmittel** nach `plan_stufe_a.md`: Stufe A (nur der Parser) ist bis A8 erledigt (`*p`, mehrere
  Deklaratoren, `do ... while`, `switch`, `?:`, Zeigerarithmetik, das Komma im `for`, `sizeof` eines Ausdrucks).
  Offen: `goto` (A9) und `int` mit `unsigned` ohne Cast (A10), beide nur nach Entscheidung; `n + p` bleibt ein Fehler
  (bräuchte eine neue Operation in den Back-Ends).
- **`switch` in `cbelle.c`:** die Operatoren der fünf Back-Ends, die bedingten Sprünge von RISC-V, die Escapes in
  Strings und die Fixups der fünf Dateiformate. Das neue `cbelle.exe` übersetzt alle Programme Byte für Byte wie
  das alte.
- **`struct` in `cbelle.c`: erledigt.** Die 52 parallelen Tabellen (die 44 von 0.18.0 und 8 für `struct` selbst)
  sind 14 Tabellen aus Records; jede wächst mit einer Zeile statt mit bis zu 13, ein neues Feld steht an einer
  Stelle. Die erzeugten Bytes aller Programme sind gleich geblieben; `cbelle.exe` wurde 1 KB größer (91.648 Bytes),
  die Selbstübersetzung gleich schnell (Median 47 ms mit Prozessstart, vorher wie nachher).

## Bekannte Schwächen

- `sizeof` ist in cbelle ein `int`, in C ein `unsigned` (`size_t`): `-1 < sizeof x` ist in C falsch, in cbelle wahr.
- Eine Funktion mit Wert, die ohne `return` endet, wird nicht gemeldet (aBelle meldet das).
- Eine Deklaration als Rumpf von `if`/`while` ohne Block (`if (x) int y = 1;`) wird angenommen; in C ist das
  ungültig. (Bei `do` ist es ein Fehler.)
- Eine deklarierte Funktion ohne Rumpf, die es in kernel32.dll (auf Linux: in der libc) nicht gibt, fällt erst beim
  Laden des Programms auf.
- Auch unbenutzte Deklarationen ohne Rumpf werden importiert.
- Feste Grenzen bleiben bei: Kommandozeile (16 Argumente, 4096 Zeichen), Dateinamen (1024), Meldungstext (1024).
- Konstantenausdrücke rechnen ohne Überlaufprüfung; `INT_MIN / -1` führt beim Übersetzen zu einem Divisionsfehler.
- `x86emu` muss um jeden Befehl erweitert werden, den eine Änderung am Backend neu erzeugt. Unbekannte Befehle
  meldet er mit Adresse und Exit-Code 99.

## Bootstrap von Hand

Mit gcc (Linux, macOS, WSL, MinGW):

```
gcc -funsigned-char -fwrapv -Dmain=cbelle_main -c cbelle.c
gcc -c boot.c
gcc -o cbelle_a cbelle.o boot.o
./cbelle_a cbelle.c cbelle.exe --map cbelle.map
```

`-funsigned-char` ist nötig, weil das Subset `char` als vorzeichenlos festlegt; `-fwrapv`, weil es mit 32-Bit-Umlauf
rechnet. Auf Windows ist danach kein fremder Compiler mehr nötig: `cbelle.exe cbelle.c neu.exe`.

Auf Linux danach cbelle für Linux, ohne `boot.c` (der Teil von `cbelle.c` über die libc):

```
./cbelle_a cbelle.c cbelle_linux --target linux-x64       # oder linux-x86, linux-arm, linux-arm64
./cbelle_linux cbelle.c cbelle_linux2 --target linux-x64
cmp cbelle_linux cbelle_linux2
```

Prüfung ohne Windows:

```
gcc -O2 -o x86emu x86emu.c
./x86emu cbelle.exe cbelle.c neu.exe
cmp cbelle.exe neu.exe
```

Mit `EMU_STATS=1` gibt der Emulator am Ende die Zahl der ausgeführten Befehle aus (Selbstübersetzung: rund
92 Millionen).
