# Asmonite

[Deutsch](README.de.md) | English

**Asmonite** is an assembler with an editor and a debugger for Windows. **Dismonite** is a disassembler
and debugger that reads existing programs. Both are free, run on Windows without an installer, and
work with 32-bit and 64-bit Intel code, with ARM, with Xtensa on the ESP32 and the ESP32-S3, and with RISC-V (32 and 64 bits) on the
ESP32-C3, the ESP32-S31, the Raspberry Pi Pico 2 and the MangoPi MQ-Pro (Allwinner D1). With them comes **C**,
compiled by cBelle, the own small C compiler of Asmonite, for Windows and the boards (ESP32, ESP32-S3, ESP32-C3,
ESP32-S31, Raspberry Pi Pico and Pico 2), debugged in Asmonite line by line in its source.

Current version: **0.18.0** | Website: [asmonite.com](https://asmonite.com) and
[dismonite.com](https://dismonite.com) | Chat: [Discord](https://discord.gg/vVf7yqpyR)

![The Asmonite editor](assets/editor.png)

## What it does

**Asmonite** (editor, assembler, debugger)
- Writes real programs from `.asm` files: Windows PE (x86, x64, ARM64, ARM32/Thumb-2) and DOS (`.com`, `.exe`).
- Syntax like NASM/MASM in Intel notation, plus `func`, `call Name(args)`, `if` / `else` and `do ... while`
  for readable code. Differences to NASM: [docs/en/nasm-differences.md](docs/en/nasm-differences.md).
- **F1 explains the line under the cursor:** syntax, flags, example, the imported Windows function with its
  parameters, DOS and BIOS interrupts. In English and German.
- Which groups of instructions each architecture has and which are still missing (AVX, the DSP extension of Arm,
  RISC-V floating point ...): [docs/en/instruction-sets.md](docs/en/instruction-sets.md).
- Debugger: breakpoints, step over / into, run to cursor, registers (changes in red), stack, memory,
  watch window, program output. Windows programs run on this computer, x64 through a helper process,
  ARM programs on a Windows-on-ARM computer, DOS programs in QEMU with FreeDOS.
- **Raspberry Pi Pico 2 and Pico (also W):** Arm (Cortex-M33, Cortex-M0+) with `.target pico2` / `.target pico`,
  **with nothing but the USB cable**: the console of Asmonite goes onto the board once (BOOTSEL, Prepare Board), then
  files, programs, F9 and the debugger (breakpoints, steps, pause) go over that cable. Programs in the flash and for
  the RISC-V cores (Hazard3) of the Pico 2: UF2 files for the BOOTSEL drive. On the Pico W, the Pico 2 W and the clone
  "Pico W-2023" the **WiFi** too (ping, DHCP, `name.local`, also while a program runs). Guide:
  [docs/en/riscv-pico2.md](docs/en/riscv-pico2.md).
- **The Board Manager** (menu Board) is the place for the boards: plug in a new board, click **Prepare Board**,
  done. After that the files and programs on the board, the WiFi, the clock, and for each board only the buttons that
  fit it: [docs/en/board-manager.md](docs/en/board-manager.md).
- **The console** on the board is a small shell, not an interpreter: files in the flash, programs as commands with
  arguments, autostart, WiFi, ping and `name.local`; about 16 KB on the ESP32: [docs/en/console.md](docs/en/console.md).
- **Which board is debugged how** (all but the Blue Pill with the USB cable alone) and how its serial output
  reaches the PC (the tab Serial): [docs/en/boards.md](docs/en/boards.md).
- **ESP32 and ESP32-S3:** Xtensa (`.arch xtensa`, `.target esp32` / `.target esp32s3`), also in C. A small
  **console** of Asmonite lives in the flash of the board, with files: F9 runs a program over it and debugs it,
  **without a JTAG probe, without the BOOT button, without a reset**; output and Stop in the tab Serial. The Board
  Manager prepares a new board (Prepare Board), F9 keeps the console up to date by itself. The **WiFi** (open
  networks and WPA2, DHCP, DNS, ping, UDP, TCP, mDNS) runs without ESP-IDF as a service of the console on the second
  core, also while the debugger holds the program at a breakpoint; `wlan set` stores the network on the board, which
  then answers ping and `name.local` also without a program (`name set`, a password for telnet with `passwd set`).
  Guides: [docs/en/esp32.md](docs/en/esp32.md), [docs/en/esp32s3.md](docs/en/esp32s3.md).
- **C:** cBelle (`cbelle.exe` in the ZIP), a subset of C without floating point, for Windows (x86) and the boards;
  F9 compiles and debugs in the source, with the variables under the mouse. One program for every board: without a
  line `#pragma target` Asmonite compiles for the board of the tab Serial. The language:
  [asmonite.com/en/c.html](https://asmonite.com/en/c.html) and [cBelle/README.md](cBelle/README.md) (in German);
  examples in [examples/common](examples/common). Before it came aBelle, a small language with the look of Python.
- **ESP32-C3:** RISC-V with `.target esp32c3`; F7 loads the program into the RAM or writes it into the flash over the
  USB port of the chip and debugs it, **with one cable, without a debug probe**. The console of Asmonite with the
  WiFi as on the ESP32. Guide: [docs/en/esp32c3.md](docs/en/esp32c3.md).
- **ESP32-S31:** the new RISC-V chip of Espressif with `.target esp32s31`: the console of the C3 with the WiFi, C,
  the debugger over its USB JTAG. [docs/en/boards.md](docs/en/boards.md).
  The **LilyGO T-PicoC3** (an RP2040 and an ESP32-C3 on one board, its display): [docs/en/t-picoc3.md](docs/en/t-picoc3.md).
- **STM32F103 (Blue Pill):** Arm Cortex-M3 with `.target stm32f103`; F7 loads the program into the RAM or writes it into
  the flash over a CMSIS-DAP debug probe, and debugs it. Guide: [docs/en/stm32.md](docs/en/stm32.md).
- **MangoPi MQ-Pro (Allwinner D1):** RISC-V with 64 bits (`.arch riscv64`, `.target d1`); F9 loads the program over USB
  (the FEL mode of the boot ROM) and debugs it, **with one cable, without JTAG**. Guide: [docs/en/d1.md](docs/en/d1.md).

![A program on the ESP32 at a breakpoint while the WiFi runs](assets/esp32-wifi-debug.png)

**Dismonite** (disassembler, debugger)
- Opens Windows (PE: x86, x64, ARM, ARM64), DOS (MZ) and ARM Linux (ELF) programs.
- Follows the code from the entry point, lets you mark code and data, add comments, and saves them next to the program.
- **Exports the result as `.asm`** that Asmonite assembles back to the same file, byte for byte.
- Debugs the program, with the same instruction help.

![Dismonite debugging a Windows program](assets/dismonite-debug-pe.png)

## Download

Get the ZIP from the [Releases](../../releases) page or from [asmonite.com](https://asmonite.com).
Unpack it anywhere and start `Asmonite.exe` or `Dismonite.exe`; there is nothing to install.
The ZIP file has a SHA-256 sum next to it.

Small unsigned programs are sometimes flagged by virus scanners because of their heuristics.
The sums let you check that the file is the one that was published.

## What is in this repository

| Folder | Content |
|--------|---------|
| [`docs/`](docs) | Guides and the differences to NASM, in English and German |
| [`reference/`](reference) | The instruction help of the programs (F1) as text: x86, x64, ARM, ARM64, RISC-V, Windows API, DOS |
| [`examples/`](examples) | The example programs, each one gone through again and tested on its boards: in `examples/common` programs in C for every board (hello, blink, runs, args, scan, dns, ntp, ping, httpget, webserver …), in `examples/<board>` the ones for one board; more follow one by one |
| [`cBelle/`](cBelle) | The library of cBelle that the examples take in with `#include`: `lib/` (`net.c`: the small IP stack, `tcp.c`, `tls.c`, `console_text.c`) and for each board `console.c`, `wifi.c` and `cpuclock.c`; with the description of the language (`README.md`, in German); the same files as in the ZIP |
| [`CHANGELOG.md`](CHANGELOG.md) | What changed in each version |

The programs themselves are in the release ZIP, not in this repository.

## Example

```
.format pe console
.arch i386
.import msvcrt.dll cdecl printf
.import kernel32.dll ExitProcess

.code
start:
    call [printf](text)
    call [ExitProcess](0)

.data
text db 'Hello from Asmonite', 10, 0
```

Open it in Asmonite, press **F9**: the program is built next to the source and started in the debugger.

## License

Free to use, privately and commercially; see [LICENSE.txt](LICENSE.txt). Your own programs belong to you.

Copyright (c) 2026 Nils Belde
