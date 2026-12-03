# Asmonite

[Deutsch](README.de.md) | English

**The multitarget microcontroller programming environment for Windows.** Three architectures, many boards, one
tool. **Program. Upload. Run and test.**

Asmonite builds programs in **C** or **assembly** for the board on the USB cable and runs them there (F9). The
debugger works right on the board: breakpoints, single step (step into), step over and run to cursor, in the C
source as well as in assembly. The same C program runs on each of these boards. The Asmonite console on the board
provides the WiFi: ping, DHCP, `name.local`, even while a program is running.
**Without ESP-IDF, without an SDK, without OpenOCD, without a debug probe.**

| Architecture | Boards |
|---|---|
| **Xtensa** | ESP32, ESP32-S3 |
| **RISC-V** | ESP32-C3, ESP32-S31 |
| **Arm Cortex-M** | Raspberry Pi Pico, Pico 2 (also W) |

These chips are in a great many current boards: the DevKits of Espressif, boards from LilyGO, Seeed (XIAO),
M5Stack, the Picos and their clones. Tested with the boards listed in [docs/en/boards.md](docs/en/boards.md).

Free, one small ZIP, nothing to install. Current version: **0.19.0** | Website:
[asmonite.com](https://asmonite.com) | Chat: [Discord](https://discord.gg/vVf7yqpyR)

![A C program on the ESP32 at a breakpoint while the WiFi runs](assets/esp32-wifi-debug.png)

## On the board

- **Asmonite recognises a board as soon as it is plugged in.** The **Board Manager** (menu Board) opens and shows
  which board it is; one click on **Prepare Board...** puts the console on it. Asmonite finds the COM port and the
  board type by itself. After that: the files and programs on the board, the WiFi, the clock, and for each board only
  the buttons that fit it. A console that needs an update shows in orange.
  [docs/en/board-manager.md](docs/en/board-manager.md)
- **C with cBelle**, the small C compiler of Asmonite (`cbelle.exe` in the ZIP): a subset of C without
  floating point, compiled in milliseconds. One program for every board: without a line `#pragma target` Asmonite
  compiles for the board of the tab Serial. The language: [asmonite.com/en/c.html](https://asmonite.com/en/c.html)
  and [cBelle/README.md](cBelle/README.md) (in German).
- **Debugging over the USB cable**: Asmonite uploads and runs the program (F9), then breakpoints, F7 / F8, run to
  cursor, pause, the variables in Watch and under the mouse; registers and memory for assembly. No JTAG probe, no BOOT
  button, no reset. Output and Stop in the tab Serial.
- **F1 explains the line under the cursor**: the words and operators of C and the functions of the console, the
  instructions of Xtensa, RISC-V and Arm with syntax, flags and an example. In English and German.
- **The console** on the board is a small shell, not an interpreter: files in the flash, programs as commands with
  arguments, autostart, WiFi, ping and `name.local`; about 16 KB on the ESP32. [docs/en/console.md](docs/en/console.md)
- **WiFi without ESP-IDF**: open networks and WPA2, DHCP, DNS, ping, UDP, TCP, mDNS, as a service of the console,
  also while the debugger holds the program at a breakpoint. `wlan set` stores the network on the board, which then
  answers ping and `name.local` without a program. On the Pico W, the Pico 2 W and the clone "Pico W-2023" too.
- **Examples in C** for every board ([examples/common](examples/common)): hello, blink, runs, args, bench, and the
  network: dhcp, dns, ntp, ping, scan, arpscan, udpecho, wol, httpget, httpsget (TLS 1.3), webserver; per board
  setclock, clockspeed, telnetd, sensors and displays. Each one tested on its boards.
- **Assembly** for the boards: `.target esp32`, `esp32s3`, `esp32c3`, `esp32s31`, `pico`, `pico2`; examples that go
  through the important instructions step by step.

Guides per board: [ESP32](docs/en/esp32.md), [ESP32-S3](docs/en/esp32s3.md), [ESP32-C3](docs/en/esp32c3.md),
[Raspberry Pi Pico 2 and Pico](docs/en/riscv-pico2.md), [LilyGO T-PicoC3](docs/en/t-picoc3.md); which board is
debugged how: [docs/en/boards.md](docs/en/boards.md).

## Example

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

Open it in Asmonite with the board on the USB cable, **run it (F9)**: the LED blinks. Set a breakpoint on a line and
run it again (F9): the program stops there, F8 goes on line by line. The full example:
[examples/common/blink.c](examples/common/blink.c).

## Also in Asmonite

The tool began as an assembler for Windows, and all of that is still there:

- **Assembler for Windows and DOS**: real programs from `.asm` files, Windows PE (x86, x64, ARM64, ARM32/Thumb-2)
  and DOS (`.com`, `.exe`); syntax like NASM/MASM in Intel notation, plus `func`, `call Name(args)`, `if` / `else`
  and `do ... while`. Differences to NASM: [docs/en/nasm-differences.md](docs/en/nasm-differences.md). C for Windows
  too (an x86 exe, functions of DLLs with `#pragma import`).
- **Debugger**: Windows programs on this computer, x64 through a helper process, ARM programs on a Windows-on-ARM
  computer, DOS programs in QEMU with FreeDOS. F1 also explains the imported Windows functions and DOS and BIOS
  interrupts.
- **More boards**: the **STM32F103 "Blue Pill"** (Arm Cortex-M3) over a CMSIS-DAP debug probe
  ([docs/en/stm32.md](docs/en/stm32.md)), the **MangoPi MQ-Pro** (Allwinner D1, RISC-V with 64 bits) over USB in the
  FEL mode of its boot ROM ([docs/en/d1.md](docs/en/d1.md)).
- Which groups of instructions each architecture has and which are still missing:
  [docs/en/instruction-sets.md](docs/en/instruction-sets.md).
- **Dismonite**, the disassembler and debugger ([dismonite.com](https://dismonite.com)): opens Windows (PE: x86,
  x64, ARM, ARM64), DOS (MZ) and ARM Linux (ELF) programs, follows the code from the entry point; code and data can
  be marked and commented. Dismonite **exports the result as `.asm`** that Asmonite assembles back to the same file,
  byte for byte.

![The Asmonite editor](assets/editor.png)

## Download

Get the ZIP from the [Releases](../../releases) page or from [asmonite.com](https://asmonite.com).
Unpack it anywhere and start `Asmonite.exe` or `Dismonite.exe`; there is nothing to install.
The ZIP file has a SHA-256 sum next to it.

Small unsigned programs are sometimes flagged by virus scanners because of their heuristics.
The sums show whether the file is the one that was published.

## What is in this repository

| Folder | Content |
|--------|---------|
| [`docs/`](docs) | Guides for the boards, the Board Manager and the console, and the differences to NASM, in English and German |
| [`examples/`](examples) | The example programs, each one tested on its boards: in `examples/common` programs in C for every board, in `examples/<board>` the ones for one board |
| [`cBelle/`](cBelle) | The library of cBelle that the examples take in with `#include`: `lib/` (`net.c`: the small IP stack, `tcp.c`, `tls.c`, `console_text.c`) and for each board `console.c`, `wifi.c` and `cpuclock.c`; with the description of the language (`README.md`, in German); the same files as in the ZIP |
| [`boards/`](boards) | The consoles of the boards, in assembly |
| [`reference/`](reference) | The instruction help of the programs (F1) as text: Xtensa, RISC-V, ARM, ARM64, x86, x64, Windows API, DOS |
| [`CHANGELOG.md`](CHANGELOG.md) | What changed in each version |

The programs themselves are in the release ZIP, not in this repository.

## License

Free to use, privately and commercially; see [LICENSE.txt](LICENSE.txt).
Programs written with it belong to their authors.

Copyright (c) 2026 Nils Belde
