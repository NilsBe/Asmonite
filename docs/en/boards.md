# The boards of Asmonite: debugging and serial output

Which boards Asmonite runs programs on, how it debugs them over their USB cable, and how what a program writes
reaches the PC. The details are in the guide of each board.

> **The examples of this page:** the examples in C are released ([examples/README.md](../../examples/README.md)). Those
> in assembly (`examples/<board>/…`) are being gone through again and come into the folder `examples/` one by one; until
> then they are not in the ZIP and not in the public repository.

| Board | Chip, cores | Debugging over the USB cable | Serial output to the PC | Guide |
|---|---|---|---|---|
| Raspberry Pi Pico 2 | RP2350: Arm Cortex-M33, RISC-V Hazard3 | yes, the Arm cores over the debug monitor of the console of Asmonite: RAM, pause; programs in the flash and for the RISC-V cores run as a UF2 file | yes, the console over the USB cable | [riscv-pico2.md](riscv-pico2.md) |
| Raspberry Pi Pico | RP2040: Arm Cortex-M0+ | yes, over the debug monitor of the console of Asmonite: RAM, pause; programs in the flash run as a UF2 file | yes, the console over the USB cable | [riscv-pico2.md](riscv-pico2.md) |
| LilyGO T-PicoC3 | RP2040 and ESP32-C3 (RISC-V) | yes, both chips (the RP2040 over its USB boot, the C3 over its USB JTAG) | the C3 over its USB port; the RP2040 none | [t-picoc3.md](t-picoc3.md) |
| STM32F103 "Blue Pill" | Arm Cortex-M3 | no: only over a debug probe at its SWD pins (RAM, flash, pause) | over the UART of the probe | [stm32.md](stm32.md) |
| ESP32 | Xtensa LX6 | yes, over the USB serial chip of the board (a debug monitor of Asmonite): RAM, flash, pause | yes, UART0 over the same chip: under the debugger too | [esp32.md](esp32.md) |
| ESP32-S3 | Xtensa LX7 | yes, over the USB JTAG of the chip: RAM, flash, pause | yes, the COM port of the USB port of the chip | [esp32s3.md](esp32s3.md) |
| ESP32-C3 | RISC-V | yes, over the USB JTAG of the chip: RAM, flash, pause | yes, the COM port of the USB port of the chip | [esp32c3.md](esp32c3.md) |
| ESP32-S31 | RISC-V (two HP cores, an LP core) | yes, core 0 over the USB JTAG of the chip: RAM (the console of Asmonite starts the program), pause | yes, the COM port of the USB port of the chip | (this page) |
| MangoPi MQ-Pro | Allwinner D1: RISC-V, 64 bits | yes, over the FEL mode of the boot ROM: RAM, no pause | only with a USB serial adapter at UART0 | [d1.md](d1.md) |

Every board here but the Blue Pill needs nothing but its USB cable: no debug probe, no wires to solder.

## The Board Manager

**Board > Board Manager** shows the boards plugged in and, for each, only what works with it: preparing a new
board (**Prepare Board...**), its files and programs, the WiFi, the clock and the buttons for the board. When a
board is plugged in for the first time, it opens by itself. All about it: **[board-manager.md](board-manager.md)**.

## The tab Serial

The tab **Serial** next to the output window is a small terminal for the COM ports. Under the debugger it shows what
the program writes by itself:

- **ESP32:** the debug monitor of Asmonite has the COM port of the board; the tab shows the output of the program,
  Connect is off while the session lasts.
- **ESP32-S3, ESP32-C3:** the tab connects to the COM port of the chip when the program is loaded (the reset into
  the boot ROM and the flash use that port before); Connect stays usable.
- **Pico 2, Pico:** the tab is at the COM port of the console at the USB cable; under the debugger the monitor of the
  console has it, and the tab shows what the program writes.
- **Blue Pill over a debug probe:** the tab connects to the COM port of the probe (its connector "U", a UART) when
  the program is loaded (see [stm32.md](stm32.md)).
- **The Pico over its USB boot, the D1:** no serial output of their own; with a USB serial adapter at their UART
  the tab shows it after Connect.
- **The RP2040 of the T-PicoC3:** none (its UART goes to the ESP32-C3 of the board).

**Without the debugger the tab connects by itself** to a board of Espressif (an ESP32 behind its USB serial chip
first, else the USB port of an ESP32-S3 or ESP32-C3): when Asmonite starts and as soon as the board is plugged in. It
holds the port; the Board Manager, the debugger and the boot ROM get it while they need it, then the tab connects again.
**Disconnect** lets the port go, for another terminal say; then the tab stays off until the board is unplugged or
Connect is pressed. When the console of Asmonite says hello after a reset ("Asmonite console 8 for the ESP32 …"),
the header of the tab shows the chip, the console and the time of the start. Until then it shows what the USB tells
("ESP32 at COM14 (Silicon Labs CP210x …)", "ESP32-S3 or ESP32-C3 at COM21": both have the same USB id); the tab sends
nothing to find out more, a program that runs would take it as its input. When a debug session on the ESP32 went over
the boot ROM (no console on the board), the tab resets the board afterwards; over the console it is active again anyway.
**Stop** sends Ctrl+C: the console ends the program it started.

**Run (F9) over the console (ESP32, ESP32-S3):** when the tab is connected to the board of the program (`target "esp32"`
or `.target esp32`, `esp32s3` for the S3) and the program has no breakpoint, Asmonite puts it into the RAM over the
console (F9) and starts it there: no download mode, no BOOT button, no reset. What it writes shows in the tab, Stop ends
it, and the console says when it has ended. If a program runs, Asmonite stops it with Ctrl+C first. With a breakpoint
Asmonite debugs the program as before; so does a program for the flash (`.target esp32 flash`). For a program for a
board the command (F9) is therefore called **Run in RAM / Continue** in the menu Debug: after a reset the program is
gone.

**As a file on the board (ESP32, ESP32-S3, ESP32-C3, Pico, Pico 2):** **Project > Compile and Upload** (Ctrl+Shift+F9;
for assembler **Assemble and Upload**) compiles the program in the editor and puts it over the console as a file into
the flash of the board of the tab Serial, under the name of its source without the extension (`blink.c` becomes
`blink`; a file of that name is replaced). **Debug > Upload and Run** (Shift+F9) does the same and then lets the
console start the program from the file. It stays on the board after a reset: `run blink` in the console starts it
again, **Autostart** in the Board Manager after every reset. As when it runs a program (F9), Asmonite stops a program
that runs with Ctrl+C first and brings a console of another version up to date first.

**Updates by themselves:** before the start Asmonite compares the console in the flash with its own (by its CRC-32,
within milliseconds). When it comes from another version of Asmonite, Asmonite writes its own over the boot ROM
(ESP32 about 11 seconds, S3 about 2), then another WiFi package, and then starts the program. The files and the
network of the board stay.

**No console:** the header of the tab says so when the boot ROM finds no program in the flash (an empty board) or no
console says hello within three seconds after a start (another firmware such as MicroPython, a program of Write to
Flash and Run), and shows the button **Prepare Board**. When no console answers when a program is run (F9), Asmonite
asks: Prepare Board, or start the program with the debugger as before. Prepare Board (also in the Board Manager) writes
the console into the flash over the boot ROM and makes its file system when there is none; files of the console stay.

The boards with serial output have an example that writes "Hello, world!" this way: `examples/esp32/hello_uart_ram.asm`,
`examples/esp32s3/hello_usb_ram.asm`, `examples/esp32c3/blink_ram.asm` (a line at each change of the LEDs),
`examples/pico2/hello_console.asm`, `examples/pico/hello_console.asm` (through the console), `examples/stm32/hello_uart_ram.asm`.

## What the consoles can do

The console of Asmonite on each board, its WiFi (the W of the Pico) and the programs in C for it, as the code has them
now. The programs are compiled by cBelle, the C compiler of Asmonite
([github.com/NilsBe/cbelle](https://github.com/NilsBe/cbelle)); before it came aBelle, a small language of its own with
the look of Python. "–" is missing yet; the aim is the
same on every board, as far as its hardware allows.

| | ESP32 | ESP32-S3 | Pico, Pico 2 (W) | ESP32-C3 | ESP32-S31 |
|---|---|---|---|---|---|
| `ls`, `cat`, `rm`, `df`, `format`, `run`, `boot`, `noboot`, `info`, `help`, a program by its name | ✓ | ✓ | ✓ | ✓ | ✓ |
| `reset` | ✓ | ✓ | ✓ | ✓ | ✓ |
| `name` (the name of the board: DHCP, mDNS) | ✓ | ✓ | ✓ (W) | ✓ | ✓ |
| `passwd` (the password of telnet) | ✓ | ✓ | ✓ (W) | – | – |
| `wlan`, `wlan set`, `wlan on`, `wlan off`, `wlan clear` | ✓ | ✓ | ✓ (W, clone) | ✓ | ✓ |
| `wlan scan` | ✓ | ✓ | ✓ (W, clone) | ✓ | ✓ |
| answers ping, also while a program runs | ✓ (the WiFi service on core 1) | ✓ | ✓ (W, clone: the console in the background, every 10 ms) | ✓ (the WiFi service, every 10 ms) | ✓ (as on the C3) |
| the address by DHCP: renewed also while a program runs | – (at the prompt) | – | – (at the prompt) | ✓ | ✓ |
| `name.local` (mDNS) | ✓ (at the prompt) | ✓ (at the prompt) | ✓ (W, clone: also while a program runs) | ✓ (the WiFi service: also while a program runs) | ✓ (as on the C3) |
| `led(on)` for programs (the console) | – (programs switch GPIO 2) | – (programs: the RGB LED at GPIO 48, `rgb(48, colour)` with `rgb.c`) | ✓ | – | – (`rgb(60, colour)`: the RGB LED) |
| C: run (F9) over the console, `gpio_output`, `gpio_write` | ✓ | ✓ | ✓ | ✓ | ✓ |
| C: debug (breakpoints, F7, F8), the variables | ✓ | ✓ | ✓ | ✓ | ✓ |
| C: network programs (`ping`, `dns`, `ntp`, `httpget` …) | ✓ | ✓ | ✓ (W) | ✓ | ✓ |
| C: the clock of the core (`cpu_clock`, `cpu_clock_khz`; [clock.md](clock.md)) | ✓ (5 kHz … 240 MHz) | ✓ (10 … 240 MHz) | ✓ (1 kHz … 133 or 150 MHz) | ✓ (10 … 160 MHz) | ✓ (156 kHz … 320 MHz) |
| C: `telnetd` | ✓ | ✓ | ✓ (W) | – | – |
| C: `webserver` (the board as a web server) | ✓ | ✓ | ✓ (W) | ✓ | ✓ |

A Pico and a Pico 2 without a WiFi chip (without the W) have no network commands: `wlan`, `name` and `passwd` are
unknown there like any typo, and `help` and `info` do not list them (Prepare Board writes help.txt without those
lines).

**The clone "Pico W-2023"** has an ESP8285 at UART0 (GPIO 0 and 1) instead of the CYW43439 of a Pico W. With the
firmware of Asmonite on it (Board Manager > **Install WiFi (ESP8285)**) it is the WiFi of the console as on the Pico W:
the console names the board "Raspberry Pi Pico (WiFi: ESP8285)", and `wlan`, the network programs and
`wifi.c` run unchanged. UART0 belongs to the ESP8285 then: the console talks over the USB cable only. The
firmware (`wlan/esp8285_fw.asm`) links the libraries of the ESP8266 NONOS SDK of Espressif with `ablink`; it passes
the frames over UART0 (460800 baud) to the console, which does ARP, ping and DHCP as on the Pico W. The firmware the
ESP8285 came with (an AT firmware) is overwritten.

Files go onto every board over the packets of its console (Board Manager: Upload File...; Compile and Upload); no
console has a command to type a file in. The functions of the console for programs: the ESP32, the S3, the C3 and the S31 have the same twelve
(exit … args), the C3 and the S31 also `wifi_up` (the WiFi on), the S31 `rgb` (the RGB LED); the Pico and the Pico 2 also `led` and `wl_call` (their WiFi);
`file_write` writes a file there too (as on the ESP boards), only `flash_read` answers -1 there yet (a program reads
the flash at 0x10000000 itself).
