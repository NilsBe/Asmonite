; The version of the consoles of Asmonite: the same number on all boards (esp32, esp32s3, esp32c3, esp32s31, pico,
; pico2; each console.asm includes this file). It is what console_version() gives a program and what the packet V
; answers (the Board Manager shows it, and offers Prepare Board when the console on the board is older).
;
; The number counts what all consoles have in common: the packets (L, W, D, X, B, M, Q, R, E, Y, K, I, S, H, V ...)
; and the functions for programs. What only one board has (its WiFi, the rgb LED of the S31, ...) does not count; a
; library asks for it in its own way. A new common feature goes into all six consoles, then this number goes up by 1.
;
; History: up to 5 each console counted on its own (esp32 and esp32s3 2, esp32c3 and esp32s31 5, pico and pico2 5);
; the libraries ask with "console_version() < n" for these numbers, which stay true from 6 on.
;   6: one number for all boards; E takes the arguments of the program behind the entry (F9: Run > Parameters)
;   7: the ESP32-C3 and the ESP32-S31 stop by themselves for the debugger (packet T; only they have it, but the
;      debugger needs it there, so the Board Manager shall offer Prepare Board)
;   8: the debug monitor in the console of the ESP32-C3 (packet T entry: the debugger of the VS Code extension of
;      cBelle, over the USB port, without the USB JTAG)

CON_VERSION equ 8
