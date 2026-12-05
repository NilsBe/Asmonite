# Asmonite

Deutsch | [English](README.md)

**Die Multitarget-Programmierumgebung für Mikrocontroller, für Windows.** Drei Architekturen, viele Boards, ein
Werkzeug. **Program. Upload. Run and test.**

Asmonite übersetzt Programme in **C** oder **Assembler** für das Board am USB-Kabel und startet sie dort (F9). Der
Debugger arbeitet direkt auf dem Board: Breakpoints, Einzelschritt (Step into), Step over und Run to Cursor, im
C-Quelltext wie im Assembler. Dasselbe C-Programm läuft auf jedem dieser Boards. Die Konsole von Asmonite auf dem
Board stellt das WLAN bereit: Ping, DHCP, `name.local`, auch während ein Programm läuft.
**Ohne ESP-IDF, ohne SDK, ohne OpenOCD, ohne Debug-Probe.**

| Architektur | Boards |
|---|---|
| **Xtensa** | ESP32, ESP32-S3 |
| **RISC-V** | ESP32-C3, ESP32-S31 |
| **Arm Cortex-M** | Raspberry Pi Pico, Pico 2 (auch W) |

Diese Chips stecken in sehr vielen aktuellen Boards: den DevKits von Espressif, Boards von LilyGO, Seeed (XIAO),
M5Stack, den Picos und ihren Nachbauten. Getestet mit den Boards in [docs/de/boards.md](docs/de/boards.md).

Kostenlos, eine kleine ZIP-Datei, nichts zu installieren. Aktuelle Version: **0.21.0** | Website:
[asmonite.com](https://asmonite.com) | Chat: [Discord](https://discord.gg/vVf7yqpyR)

![Ein C-Programm auf dem ESP32 an einem Breakpoint, während das WLAN läuft](assets/esp32-wifi-debug.png)

## Auf dem Board

- **Ein angestecktes Board erkennt Asmonite von selbst.** Der **Board Manager** (Menü Board) öffnet sich und sagt,
  welches Board es ist; ein Klick auf **Prepare Board...** bringt die Konsole darauf. COM-Port und Board-Typ findet
  Asmonite selbst. Danach: die Dateien und Programme auf dem Board, das WLAN, der Takt, und bei jedem Board nur
  die Knöpfe, die zu ihm passen. Eine Konsole, die aktualisiert werden sollte, steht in Orange da.
  [docs/de/board-manager.md](docs/de/board-manager.md)
- **C mit cBelle**, dem kleinen C-Compiler von Asmonite (`cbelle.exe` im ZIP): eine Teilmenge von C ohne Gleitkomma,
  übersetzt in Millisekunden. Ein Programm für jedes Board: ohne Zeile `#pragma target` übersetzt Asmonite für das
  Board im Reiter Serial. Die Sprache: [asmonite.com/de/c.html](https://asmonite.com/de/c.html) und
  [cBelle/README.md](cBelle/README.md).
- **Debuggen über das USB-Kabel**: Asmonite lädt das Programm hoch und startet es (F9), dann Breakpoints, F7 / F8, bis
  zum Cursor, Pause, die Variablen in Watch und unter der Maus; Register und Speicher bei Assembler. Ohne JTAG-Probe,
  ohne BOOT-Taste, ohne Reset. Ausgabe und Stop im Reiter Serial.
- **F1 erklärt die Zeile unter dem Cursor**: die Wörter und Operatoren von C und die Funktionen der Konsole, die
  Befehle von Xtensa, RISC-V und Arm mit Syntax, Flags und Beispiel. Auf Deutsch und Englisch.
- **Die Konsole** auf dem Board ist eine kleine Shell, kein Interpreter: Dateien im Flash, Programme als Befehle mit
  Argumenten, Autostart, WLAN, Ping und `name.local`; beim ESP32 etwa 16 KB. [docs/de/konsole.md](docs/de/konsole.md)
- **WLAN ohne ESP-IDF**: offene Netze und WPA2, DHCP, DNS, Ping, UDP, TCP, mDNS, als Dienst der Konsole, auch während
  der Debugger das Programm an einem Breakpoint anhält. `wlan set` speichert das Netz auf dem Board, das dann auch
  ohne Programm auf Ping und `name.local` antwortet. Auch auf Pico W, Pico 2 W und dem Klon „Pico W-2023“.
- **Beispiele in C** für jedes Board ([examples/common](examples/common)): hello, blink, runs, args, bench und fürs
  Netz dhcp, dns, ntp, ping, scan, arpscan, udpecho, wol, httpget, httpsget (TLS 1.3), webserver; je Board setclock,
  clockspeed, telnetd, Sensoren und Displays. Jedes auf seinen Boards getestet.
- **Assembler** für die Boards: `.target esp32`, `esp32s3`, `esp32c3`, `esp32s31`, `pico`, `pico2`; Beispiele, die
  die wichtigen Befehle Schritt für Schritt durchgehen.

Anleitungen je Board: [ESP32](docs/de/esp32.md), [ESP32-S3](docs/de/esp32s3.md), [ESP32-C3](docs/de/esp32c3.md),
[Raspberry Pi Pico 2 und Pico](docs/de/riscv-pico2.md), [LilyGO T-PicoC3](docs/de/t-picoc3.md); welches Board wie
debuggt wird: [docs/de/boards.md](docs/de/boards.md).

## Beispiel

```c
#include "console.c"

enum { LED_PIN = 2 };   // the LED of the board (ESP32 DevKit: 2, Pico: 25)

void wait_ms(int n) {
    int t = millis();
    while (millis() - t < n) { }
}

void main() {
    println("blink");
    gpio_output(LED_PIN);
    while (1) {
        gpio_write(LED_PIN, 1);
        wait_ms(500);
        gpio_write(LED_PIN, 0);
        wait_ms(500);
    }
}
```

Mit dem Board am USB-Kabel in Asmonite öffnen und **starten (F9)**: Die LED blinkt. Einen Breakpoint auf eine Zeile
setzen und wieder starten (F9): Das Programm hält dort, F8 geht Zeile für Zeile weiter. Das ganze Beispiel:
[examples/common/blink.c](examples/common/blink.c).

## Außerdem in Asmonite

Angefangen hat das Werkzeug als Assembler für Windows, und das ist alles noch da:

- **Assembler für Windows und DOS**: echte Programme aus `.asm`-Dateien, Windows PE (x86, x64, ARM64,
  ARM32/Thumb-2) und DOS (`.com`, `.exe`); Syntax wie NASM/MASM in Intel-Schreibweise, dazu `func`, `call Name(args)`,
  `if` / `else` und `do ... while`. Unterschiede zu NASM: [docs/de/nasm-unterschiede.md](docs/de/nasm-unterschiede.md).
  C auch für Windows (eine x86-exe, Funktionen aus DLLs mit `#pragma import`).
- **Debugger**: Windows-Programme auf diesem Rechner, x64 über einen Hilfsprozess, ARM-Programme auf einem
  Windows-on-ARM-Rechner, DOS-Programme in QEMU mit FreeDOS. F1 erklärt auch die importierten Windows-Funktionen und
  die DOS- und BIOS-Interrupts.
- **Weitere Boards**: die **STM32F103 „Blue Pill“** (Arm Cortex-M3) über eine CMSIS-DAP-Debug-Probe
  ([docs/de/stm32.md](docs/de/stm32.md)), das **MangoPi MQ-Pro** (Allwinner D1, RISC-V mit 64 Bit) über USB im
  FEL-Modus seines Boot-ROMs ([docs/de/d1.md](docs/de/d1.md)).
- Welche Befehlsgruppen jede Architektur hat und welche noch fehlen:
  [docs/de/befehlssaetze.md](docs/de/befehlssaetze.md).
- **Dismonite**, der Disassembler und Debugger ([dismonite.com](https://dismonite.com)): öffnet Windows- (PE: x86,
  x64, ARM, ARM64), DOS- (MZ) und ARM-Linux-Programme (ELF), folgt dem Code ab dem Einsprung; Code und Daten
  lassen sich markieren und kommentieren. Dismonite **exportiert das Ergebnis als `.asm`**, das Asmonite wieder zu
  derselben Datei zusammensetzt, Byte für Byte.

![Der Editor von Asmonite](assets/editor.png)

## Download

Die ZIP-Datei gibt es auf der Seite [Releases](../../releases) und auf [asmonite.com](https://asmonite.com).
Irgendwo entpacken und `Asmonite.exe` oder `Dismonite.exe` starten; es gibt nichts zu installieren.
Zur ZIP-Datei gehört eine SHA-256-Prüfsumme.

Kleine unsignierte Programme werden von Virenscannern wegen ihrer Heuristik manchmal gemeldet.
Mit den Prüfsummen lässt sich nachprüfen, dass die Datei die veröffentlichte ist.

## Was in diesem Repository liegt

| Ordner | Inhalt |
|--------|--------|
| [`docs/`](docs) | Anleitungen für die Boards, den Board Manager und die Konsole, und die Unterschiede zu NASM, auf Deutsch und Englisch |
| [`examples/`](examples) | Die Beispielprogramme, jedes auf seinen Boards getestet: in `examples/common` Programme in C für jedes Board, in `examples/<board>` die für ein Board |
| [`cBelle/`](cBelle) | Die Bibliothek von cBelle, die die Beispiele mit `#include` einbinden: `lib/` (`net.c`: das kleine IP-Netz, `tcp.c`, `tls.c`, `console_text.c`) und je Board `console.c`, `wifi.c` und `cpuclock.c`; dazu die Beschreibung der Sprache (`README.md`); dieselben Dateien wie in der ZIP-Datei |
| [`boards/`](boards) | Die Konsolen der Boards, in Assembler |
| [`reference/`](reference) | Die Befehlsinfo der Programme (F1) als Text: Xtensa, RISC-V, ARM, ARM64, x86, x64, Windows-API, DOS |
| [`CHANGELOG.md`](CHANGELOG.md) | Was sich in welcher Version geändert hat |

Die Programme selbst liegen in der ZIP-Datei der Releases, nicht in diesem Repository.

## Lizenz

Frei nutzbar, privat und gewerblich; siehe [LICENSE.txt](LICENSE.txt). Eigene Programme gehören ihren Autoren.

Copyright (c) 2026 Nils Belde
