; The debug monitor of the console of the ESP32-S3 (included by console.asm): a program from the PC runs under the
; debugger over the console, over the same USB port, without the USB JTAG (the debugger of the VS Code extension of
; cBelle; Asmonite debugs over the USB JTAG). It is the debug monitor of the ESP32 (src/debugger/esp32mon.asm), the
; same bytes on the line, in the console: the USB port in place of UART0, the host of the console (dbg_host).
;
; T 0 flags with flags bit 1 (pk_debug): the console calls dbg_host as for the USB JTAG, but with the vectors of the
; monitor (mon_vectors; vars+264), so that a break (the debug exception, level 6), the step of ICOUNT and every
; exception of the program come here: the registers of the current window go into mon_save, the monitor sends
; A5 5A '!' and waits for commands (one byte each, numbers as 4 bytes, the low one first):
;   i               -> "AsmoMon1"
;   R               -> the 27 words of mon_save
;   W  27 words     -> 'k'           (a0..a15, pc, ps, sar, lbeg, lend, lcount; windowbase and windowstart stay)
;   r  addr n       -> n words from addr
;   w  addr n words -> 'k'
;   c               -> runs on (rfi 6 to pc with ps), '!' at the next stop
;   s               -> one instruction (ICOUNT -2, ICOUNTLEVEL 6), '!' after it
;   p               -> nothing (a pause that came too late: the program had stopped already)
;   q               -> the program ends, back to the console (rf_dbg: "Program stopped by the debugger.")
; The first stop is the break of dbg_host: the debugger starts the program from there as callx8 does (pc at its
; entry, the way back to jt_dh_end 0x403C0838 in a8 with the bits of call8). The end stops at the break of dh_end (a10
; the code), exit at rf_dbgbreak (a2 the code, a3 how; vars+188); c behind them lets the console go on.
; mon_save: 0..15 a0..a15, 16 pc, 17 ps, 18 sar, 19 windowbase, 20 windowstart, 21 lbeg, 22 lend, 23 lcount,
;       24 the cause (debugcause; 0x100 + exccause for an exception; 0x200 a double exception; 0x300 a pause),
;       25 excvaddr, 26 0
; The monitor uses only the registers of the window of the stop (saved first) and call0, never a windowed call. r and
; w take the IRAM (0x40378000 .. 0x403DFFFF) through its data bus (0x6F0000 lower).
;
; The pause: while the program runs (after c), a byte over the USB port raises the interrupt SERIAL_OUT_RECV_PKT,
; which key_on leads to the CPU interrupt 14, the NMI (level 7, above the level 5 of the program). The NMI takes the
; bytes and stops the program as a break does. Not when the NMI came in the monitor itself (interrupt level 6 and up)
; or in an exception of the program (EXCM, the handlers of the windows): then it switches the interrupt on again and
; returns, and the debugger sends again. The interrupt is on only while the program runs after c.

MON_IRAM     equ 0x40378000             ; r and w: the IRAM through the bus of the data
MON_IEND     equ 0x403E0000
MON_ALIAS    equ 0x006F0000

; ---- the vector table (VECBASE while a program runs under the monitor) ----
  align 1024
mon_vectors:
mon_WindowOverflow4:                  ; 0x000
  s32e  a0, a5, -16
  s32e  a1, a5, -12
  s32e  a2, a5, -8
  s32e  a3, a5, -4
  rfwo
  align 64
mon_WindowUnderflow4:                 ; 0x040
  l32e  a0, a5, -16
  l32e  a1, a5, -12
  l32e  a2, a5, -8
  l32e  a3, a5, -4
  rfwu
  align 64
mon_WindowOverflow8:                  ; 0x080
  s32e  a0, a9, -16
  l32e  a0, a1, -12
  s32e  a1, a9, -12
  s32e  a2, a9, -8
  s32e  a3, a9, -4
  s32e  a4, a0, -32
  s32e  a5, a0, -28
  s32e  a6, a0, -24
  s32e  a7, a0, -20
  rfwo
  align 64
mon_WindowUnderflow8:                 ; 0x0C0
  l32e  a1, a9, -12
  l32e  a0, a9, -16
  l32e  a7, a1, -12
  l32e  a2, a9, -8
  l32e  a4, a7, -32
  l32e  a3, a9, -4
  l32e  a5, a7, -28
  l32e  a6, a7, -24
  l32e  a7, a7, -20
  rfwu
  align 64
mon_WindowOverflow12:                 ; 0x100
  s32e  a0, a13, -16
  l32e  a0, a1, -12
  s32e  a1, a13, -12
  s32e  a2, a13, -8
  s32e  a3, a13, -4
  s32e  a4, a0, -48
  s32e  a5, a0, -44
  s32e  a6, a0, -40
  s32e  a7, a0, -36
  s32e  a8, a0, -32
  s32e  a9, a0, -28
  s32e  a10, a0, -24
  s32e  a11, a0, -20
  rfwo
  align 64
mon_WindowUnderflow12:                ; 0x140
  l32e  a1, a13, -12
  l32e  a0, a13, -16
  l32e  a11, a1, -12
  l32e  a2, a13, -8
  l32e  a4, a11, -48
  l32e  a8, a11, -32
  l32e  a3, a13, -4
  l32e  a5, a11, -44
  l32e  a6, a11, -40
  l32e  a7, a11, -36
  l32e  a9, a11, -28
  l32e  a10, a11, -24
  l32e  a11, a11, -20
  rfwu
  align 64
mon_Level2Vector:                     ; 0x180 (masked: the program runs at interrupt level 5)
  j     mon_kexc
  align 64
mon_Level3Vector:                     ; 0x1C0
  j     mon_kexc
  align 64
mon_Level4Vector:                     ; 0x200
  j     mon_kexc
  align 64
mon_Level5Vector:                     ; 0x240
  j     mon_kexc
  align 64
mon_DebugExceptionVector:             ; 0x280
  j     mon_debug
  align 64
mon_NMIExceptionVector:               ; 0x2C0
  j     mon_nmi
  align 64
mon_KernelExceptionVector:            ; 0x300
  j     mon_kexc
  align 64
mon_UserExceptionVector:              ; 0x340
  j     mon_kexc
  align 64
mon_Unused:                           ; 0x380
  j     mon_kexc
  align 64
mon_DoubleExceptionVector:            ; 0x3C0
  j     mon_dexc
  align 64

; ---- literals ----
lit_mon_save:  dd mon_save
lit_mon_ntmp:  dd mon_ntmp
lit_mon_quit:  dd rf_dbg              ; q: the program ends there ("Program stopped by the debugger.")
lit_mon_usb:   dd 0x60038000          ; USB Serial/JTAG: EP1 +0, EP1_CONF +4, INT_ENA +0x10, INT_CLR +0x14
lit_mon_id1:   dd 0x6F6D7341          ; "Asmo"
lit_mon_id2:   dd 0x316E6F4D          ; "Mon1"
lit_mon_notexcm: dd 0xFFFFFFEF
lit_mon_wait:  dd 20000000            ; how long a byte waits for room in the FIFO (0.5 s at 40 MHz): then it is dropped
lit_mon_iram:  dd MON_IRAM
lit_mon_iend:  dd MON_IEND
lit_mon_alias: dd MON_ALIAS

; ---- the stops ----
  align 4
mon_debug:
  wsr   a0, excsave6
  l32r  a0, lit_mon_save
  s32i  a1, a0, 4
  s32i  a2, a0, 8
  s32i  a3, a0, 12
  s32i  a4, a0, 16
  s32i  a5, a0, 20
  s32i  a6, a0, 24
  s32i  a7, a0, 28
  s32i  a8, a0, 32
  s32i  a9, a0, 36
  s32i  a10, a0, 40
  s32i  a11, a0, 44
  s32i  a12, a0, 48
  s32i  a13, a0, 52
  s32i  a14, a0, 56
  s32i  a15, a0, 60
  rsr   a1, excsave6
  s32i  a1, a0, 0
  rsr   a1, epc6
  s32i  a1, a0, 64
  rsr   a1, eps6
  s32i  a1, a0, 68
  rsr   a1, debugcause
  s32i  a1, a0, 96
  movi  a1, 0
  s32i  a1, a0, 100
  j     mon_common

mon_kexc:
  wsr   a0, excsave1
  l32r  a0, lit_mon_save
  s32i  a1, a0, 4
  s32i  a2, a0, 8
  s32i  a3, a0, 12
  s32i  a4, a0, 16
  s32i  a5, a0, 20
  s32i  a6, a0, 24
  s32i  a7, a0, 28
  s32i  a8, a0, 32
  s32i  a9, a0, 36
  s32i  a10, a0, 40
  s32i  a11, a0, 44
  s32i  a12, a0, 48
  s32i  a13, a0, 52
  s32i  a14, a0, 56
  s32i  a15, a0, 60
  rsr   a1, excsave1
  s32i  a1, a0, 0
  rsr   a1, epc1
  s32i  a1, a0, 64
  rsr   a1, ps
  s32i  a1, a0, 68
  rsr   a1, exccause
  addmi a1, a1, 256
  s32i  a1, a0, 96
  rsr   a1, excvaddr
  s32i  a1, a0, 100
  j     mon_common

mon_dexc:
  wsr   a0, excsave1
  l32r  a0, lit_mon_save
  s32i  a1, a0, 4
  s32i  a2, a0, 8
  s32i  a3, a0, 12
  s32i  a4, a0, 16
  s32i  a5, a0, 20
  s32i  a6, a0, 24
  s32i  a7, a0, 28
  s32i  a8, a0, 32
  s32i  a9, a0, 36
  s32i  a10, a0, 40
  s32i  a11, a0, 44
  s32i  a12, a0, 48
  s32i  a13, a0, 52
  s32i  a14, a0, 56
  s32i  a15, a0, 60
  rsr   a1, excsave1
  s32i  a1, a0, 0
  rsr   a1, depc
  s32i  a1, a0, 64
  rsr   a1, ps
  s32i  a1, a0, 68
  movi  a1, 512
  s32i  a1, a0, 96
  rsr   a1, excvaddr
  s32i  a1, a0, 100
  j     mon_common

; the pause (see the head)
mon_nmi:
  wsr   a0, excsave7
  l32r  a0, lit_mon_ntmp
  s32i  a1, a0, 0
  s32i  a2, a0, 4
  s32i  a3, a0, 8
  l32r  a1, lit_mon_usb
mn_drain:
  memw
  l32i  a2, a1, 4
  bbci  a2, 2, mn_drained             ; SERIAL_OUT_EP_DATA_AVAIL
  memw
  l32i  a2, a1, 0
  j     mn_drain
mn_drained:
  movi  a2, 0
  memw
  s32i  a2, a1, 0x10                  ; INT_ENA: off
  movi  a2, -1
  s32i  a2, a1, 0x14                  ; INT_CLR
  memw
  rsr   a2, eps7
  extui a3, a2, 0, 4                  ; the interrupt level of the place of the NMI
  movi  a1, 6
  bgeu  a3, a1, mn_again              ; the monitor itself (at a stop mon_common switches it off again)
  bbsi  a2, 4, mn_again               ; EXCM: in a handler of the windows
  l32i  a1, a0, 0
  l32i  a2, a0, 4
  l32i  a3, a0, 8
  l32r  a0, lit_mon_save
  s32i  a1, a0, 4
  s32i  a2, a0, 8
  s32i  a3, a0, 12
  s32i  a4, a0, 16
  s32i  a5, a0, 20
  s32i  a6, a0, 24
  s32i  a7, a0, 28
  s32i  a8, a0, 32
  s32i  a9, a0, 36
  s32i  a10, a0, 40
  s32i  a11, a0, 44
  s32i  a12, a0, 48
  s32i  a13, a0, 52
  s32i  a14, a0, 56
  s32i  a15, a0, 60
  rsr   a1, excsave7
  s32i  a1, a0, 0
  rsr   a1, epc7
  s32i  a1, a0, 64
  rsr   a1, eps7
  s32i  a1, a0, 68
  movi  a1, 768                       ; 0x300: a pause
  s32i  a1, a0, 96
  movi  a1, 0
  s32i  a1, a0, 100
  j     mon_common
mn_again:                             ; the interrupt on again for the next byte of the debugger
  l32r  a1, lit_mon_usb
  movi  a2, 4                         ; SERIAL_OUT_RECV_PKT
  memw
  s32i  a2, a1, 0x10
  memw
  l32i  a1, a0, 0
  l32i  a2, a0, 4
  l32i  a3, a0, 8
  rsr   a0, excsave7
  rfi   7

mon_common:                           ; a0: the block
  movi  a1, 0
  s32i  a1, a0, 104
  l32r  a1, lit_mon_usb
mc_drain:                             ; what came before the stop is old (the debugger sends after the '!' only): out,
  memw                                ; else the monitor took it for a command
  l32i  a2, a1, 4
  bbci  a2, 2, mc_drained
  memw
  l32i  a2, a1, 0
  j     mc_drain
mc_drained:                           ; no pause while the monitor waits
  movi  a2, 0
  memw
  s32i  a2, a1, 0x10
  movi  a2, -1
  s32i  a2, a1, 0x14
  memw
  rsr   a1, sar
  s32i  a1, a0, 72
  rsr   a1, windowbase
  s32i  a1, a0, 76
  rsr   a1, windowstart
  s32i  a1, a0, 80
  rsr   a1, lbeg
  s32i  a1, a0, 84
  rsr   a1, lend
  s32i  a1, a0, 88
  rsr   a1, lcount
  s32i  a1, a0, 92
  movi  a1, 0
  wsr   a1, icountlevel
  isync

; ---- stopped: '!' and the commands (a13 the USB port, a14 the block, a15 1: bytes wait in the FIFO) ----
mon_stopped:
  l32r  a14, lit_mon_save
  l32r  a13, lit_mon_usb
  movi  a15, 0
  movi  a2, 0xA5                      ; the mark of a stop: A5 5A '!' (the output of the program comes before it)
  call0 mon_putc
  movi  a2, 0x5A
  call0 mon_putc
  movi  a2, 33                        ; '!'
  call0 mon_putc
mon_cmd:
  call0 mon_getc
  movi  a3, 105                       ; 'i'
  bne   a2, a3, mon_not_i
  j     mon_cmd_i
mon_not_i:
  movi  a3, 82                        ; 'R'
  bne   a2, a3, mon_not_regs
  j     mon_cmd_regs
mon_not_regs:
  movi  a3, 87                        ; 'W'
  bne   a2, a3, mon_not_setregs
  j     mon_cmd_setregs
mon_not_setregs:
  movi  a3, 114                       ; 'r'
  bne   a2, a3, mon_not_read
  j     mon_cmd_read
mon_not_read:
  movi  a3, 119                       ; 'w'
  bne   a2, a3, mon_not_write
  j     mon_cmd_write
mon_not_write:
  movi  a3, 99                        ; 'c'
  bne   a2, a3, mon_not_go
  j     mon_cmd_go
mon_not_go:
  movi  a3, 115                       ; 's'
  bne   a2, a3, mon_not_step
  j     mon_cmd_step
mon_not_step:
  movi  a3, 112                       ; 'p'
  bne   a2, a3, mon_not_pause
  j     mon_cmd
mon_not_pause:
  movi  a3, 113                       ; 'q'
  bne   a2, a3, mon_not_quit
  j     mon_cmd_quit
mon_not_quit:
  movi  a2, 63                        ; '?'
  call0 mon_putc
  j     mon_cmd

mon_cmd_i:
  l32r  a6, lit_mon_id1
  call0 mon_put32
  l32r  a6, lit_mon_id2
  call0 mon_put32
  j     mon_cmd

mon_cmd_regs:
  mov   a10, a14
  movi  a11, 27
mon_regs_next:
  l32i  a6, a10, 0
  call0 mon_put32
  addi  a10, a10, 4
  addi  a11, a11, -1
  bnez  a11, mon_regs_next
  j     mon_cmd

mon_cmd_setregs:
  mov   a10, a14
  movi  a11, 27
mon_setregs_next:
  call0 mon_get32
  s32i  a6, a10, 0
  addi  a10, a10, 4
  addi  a11, a11, -1
  bnez  a11, mon_setregs_next
  movi  a2, 107                       ; 'k'
  call0 mon_putc
  j     mon_cmd

mon_cmd_read:
  call0 mon_get32
  mov   a10, a6
  call0 mon_get32
  mov   a11, a6
  call0 mon_place
  beqz  a11, mon_cmd
mon_read_next:
  l32i  a6, a10, 0
  call0 mon_put32
  addi  a10, a10, 4
  addi  a11, a11, -1
  bnez  a11, mon_read_next
  j     mon_cmd

mon_cmd_write:
  call0 mon_get32
  mov   a10, a6
  call0 mon_get32
  mov   a11, a6
  call0 mon_place
  beqz  a11, mon_write_done
mon_write_next:
  call0 mon_get32
  s32i  a6, a10, 0
  addi  a10, a10, 4
  addi  a11, a11, -1
  bnez  a11, mon_write_next
mon_write_done:
  memw
  movi  a2, 107                       ; 'k'
  call0 mon_putc
  j     mon_cmd

; q: the program ends where it stopped; the console takes over at rf_dbg (it puts its own frames, ps, the vectors and
; the interrupts back, as after Ctrl+C), with the ps of the stop without EXCM
mon_cmd_quit:
  call0 mon_flush
  movi  a1, 0
  wsr   a1, icountlevel
  l32r  a1, lit_mon_quit
  wsr   a1, epc6
  l32i  a1, a14, 68
  l32r  a2, lit_mon_notexcm
  and   a1, a1, a2
  wsr   a1, eps6
  isync
  rfi   6

mon_cmd_step:
  movi  a12, 1
  j     mon_resume
mon_cmd_go:
  movi  a12, 0

; ---- back into the program: the special registers, then a1..a15, a0 last, rfi 6 ----
mon_resume:
  call0 mon_flush
  mov   a0, a14
  l32i  a1, a0, 72
  wsr   a1, sar
  l32i  a1, a0, 84
  wsr   a1, lbeg
  l32i  a1, a0, 88
  wsr   a1, lend
  l32i  a1, a0, 92
  wsr   a1, lcount
  l32i  a1, a0, 64
  wsr   a1, epc6
  l32i  a1, a0, 68
  l32r  a2, lit_mon_notexcm
  and   a1, a1, a2
  wsr   a1, eps6
  beqz  a12, mon_no_step
  movi  a1, -2
  wsr   a1, icount
  movi  a1, 6
  wsr   a1, icountlevel
  j     mon_no_pause
mon_no_step:
  ; c: a byte over the USB port is a pause
  movi  a2, -1
  memw
  s32i  a2, a13, 0x14
  movi  a2, 4                         ; SERIAL_OUT_RECV_PKT
  s32i  a2, a13, 0x10
  memw
mon_no_pause:
  isync
  l32i  a1, a0, 4
  l32i  a2, a0, 8
  l32i  a3, a0, 12
  l32i  a4, a0, 16
  l32i  a5, a0, 20
  l32i  a6, a0, 24
  l32i  a7, a0, 28
  l32i  a8, a0, 32
  l32i  a9, a0, 36
  l32i  a10, a0, 40
  l32i  a11, a0, 44
  l32i  a12, a0, 48
  l32i  a13, a0, 52
  l32i  a14, a0, 56
  l32i  a15, a0, 60
  l32i  a0, a0, 0
  rfi   6

; ---- the USB port: a2 the byte; a3, a4, a5, a7 used; a13 the port, a15 the mark of bytes in the FIFO ----
  align 4
mon_getc:
  mov   a7, a0
mg_wait:
  call0 mon_flush
  memw
  l32i  a3, a13, 4
  bbci  a3, 2, mg_wait                ; SERIAL_OUT_EP_DATA_AVAIL
  memw
  l32i  a2, a13, 0                    ; EP1
  extui a2, a2, 0, 8
  mov   a0, a7
  ret

; a byte into the FIFO to the host: when it has room (SERIAL_IN_EP_DATA_FREE; the USB port sends a full FIFO by
; itself); no room for half a second (nobody reads): dropped
  align 4
mon_putc:
  rsr   a4, ccount
  l32r  a5, lit_mon_wait
mp_room:
  memw
  l32i  a3, a13, 4
  bbsi  a3, 1, mp_put
  rsr   a3, ccount
  sub   a3, a3, a4
  bltu  a3, a5, mp_room
  ret
mp_put:
  memw
  s32i  a2, a13, 0
  memw
  movi  a15, 1
  ret

; what waits in the FIFO goes out (WR_DONE) once it has room: the PC takes a packet of 64 bytes for one that goes on
; (as tx_flush of the console)
  align 4
mon_flush:
  beqz  a15, mf_done
  memw
  l32i  a3, a13, 4
  bbci  a3, 1, mf_done
  movi  a3, 1
  memw
  s32i  a3, a13, 4                    ; EP1_CONF: WR_DONE
  memw
  movi  a15, 0
mf_done:
  ret

; r, w: a10 the address, the IRAM through the bus of the data (a3, a4 used)
  align 4
mon_place:
  l32r  a3, lit_mon_iram
  bltu  a10, a3, mpl_ret
  l32r  a3, lit_mon_iend
  bgeu  a10, a3, mpl_ret
  l32r  a3, lit_mon_alias
  sub   a10, a10, a3
mpl_ret:
  ret

; ---- 4 bytes, the low one first: a6; a8 used ----
  align 4
mon_get32:
  mov   a8, a0
  call0 mon_getc
  mov   a6, a2
  call0 mon_getc
  slli  a2, a2, 8
  or    a6, a6, a2
  call0 mon_getc
  slli  a2, a2, 16
  or    a6, a6, a2
  call0 mon_getc
  slli  a2, a2, 24
  or    a6, a6, a2
  mov   a0, a8
  ret
  align 4
mon_put32:
  mov   a8, a0
  extui a2, a6, 0, 8
  call0 mon_putc
  extui a2, a6, 8, 8
  call0 mon_putc
  extui a2, a6, 16, 8
  call0 mon_putc
  extui a2, a6, 24, 8
  call0 mon_putc
  mov   a0, a8
  ret
