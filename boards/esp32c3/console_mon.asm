; The debug monitor of the console of the ESP32-C3 (included by console.asm): a program from the PC runs under the
; debugger over the console (packet T with its entry), over the same USB port, without the USB JTAG (the debugger of
; the VS Code extension of cBelle; Asmonite debugs over the USB JTAG, packet T without data). RV32IMC.
;
; The breakpoints are ebreak instructions that the debugger writes into the program (only while it runs; a step is
; an ebreak at each place where the instruction can go on). An ebreak of a program under the monitor is an exception
; (mcause 3): exc_entry comes here (mon_trap) with all registers of the program; the monitor saves them, says h and
; takes packets until c or k. A Ctrl+C while the program runs (key_isr) does not end it: the interrupt returns to
; mon_pause, an ebreak, with all registers as they were; mon_trap takes the pc of the interrupt from mon_ppc (reason
; 3). The monitor runs with the interrupts off on the stack of the console (below prog_sp), and reads the USB port
; itself (wait_byte; mon_in: without the WiFi of net_tick).
;
; T entry         -> k  the program that R put into the RAM starts under the monitor (as E, no arguments); it stops at
;                       its first ebreak (the debugger puts one at the entry)
; then, while it stands:
;   h reason pc   <-    the monitor: the program stands (reason 1 an ebreak, 3 Ctrl+C)
;   r             -> d  x0 .. x31, pc (33 words)
;   w 33 words    -> k  the registers (not x0)
;   m addr count  -> d  count bytes (up to 1024) of the RAM at addr (the IRAM through its data bus)
;   v addr bytes  -> k  bytes into the RAM (as m)
;   c             -> k  the program goes on (behind an ebreak that is still there: one of the program)
;   k             -> k  the program stops ("Program stopped (Ctrl+C).", then x -1)
;   P             -> k  the version, as at the prompt
;   other         -> e  (b, u, s: the C3 has no breakpoints of its own for the monitor: the debugger writes them)
; When the program ends (ret, exit, an exception, k) the console sends x and its code (a word) after its text.

MON_IRAM     equ 0x40380000             ; the RAM of m and v: the IRAM of the programs and above (its data bus 0x700000
MON_IEND     equ 0x403E0000             ; lower), the DRAM
MON_DRAM     equ 0x3FC80000
MON_DEND     equ 0x3FCE0000
MON_ALIAS    equ 0x00700000

; T with an entry (4 bytes): the program under the monitor (pk_exec with mon_on); a0 the length of the data
mon_start:
    la   t0, mon_on
    li   t1, 1
    sw   t1, 0(t0)
    j    pk_exec

; the end of a program (re_back): x and its code when it ran under the monitor (1 its code, else -1)
mon_end:
    la   t0, mon_on
    lw   t1, 0(t0)
    beqz t1, mnd_ret
    sw   zero, 0(t0)
    addi sp, sp, -16
    sw   ra, 12(sp)
    la   t0, prog_code
    lw   t1, 0(t0)
    lw   t2, 4(t0)
    li   t3, 1
    beq  t2, t3, mnd_code
    li   t1, -1
mnd_code:
    sw   t1, 0(sp)
    li   a0, 'x'
    mv   a1, sp
    li   a2, 4
    call send_packet
    call flush
    lw   ra, 12(sp)
    addi sp, sp, 16
mnd_ret:
    ret

; the pause (irq_key, irq_stop with mon_on): the interrupt returns here with the registers of the program
mon_pause:
    ebreak

; an ebreak of the program under the monitor (exc_entry; t0 is in mscratch)
mon_trap:
    la   t0, mon_regs
    sw   ra, 4(t0)
    sw   sp, 8(t0)
    sw   gp, 12(t0)
    sw   tp, 16(t0)
    sw   t1, 24(t0)
    sw   t2, 28(t0)
    sw   s0, 32(t0)
    sw   s1, 36(t0)
    sw   a0, 40(t0)
    sw   a1, 44(t0)
    sw   a2, 48(t0)
    sw   a3, 52(t0)
    sw   a4, 56(t0)
    sw   a5, 60(t0)
    sw   a6, 64(t0)
    sw   a7, 68(t0)
    sw   s2, 72(t0)
    sw   s3, 76(t0)
    sw   s4, 80(t0)
    sw   s5, 84(t0)
    sw   s6, 88(t0)
    sw   s7, 92(t0)
    sw   s8, 96(t0)
    sw   s9, 100(t0)
    sw   s10, 104(t0)
    sw   s11, 108(t0)
    sw   t3, 112(t0)
    sw   t4, 116(t0)
    sw   t5, 120(t0)
    sw   t6, 124(t0)
    csrr t1, mscratch
    sw   t1, 20(t0)
    csrr t1, mstatus
    sw   t1, 132(t0)
    li   s1, 1                          ; the reason: an ebreak
    csrr t1, mepc
    la   t2, mon_pause
    bne  t1, t2, mt_pc
    lw   t1, 136(t0)                    ; a Ctrl+C: the pc of the interrupt
    li   s1, 3
mt_pc:
    sw   t1, 128(t0)
    la   t1, prog_sp                    ; the stack of the console, below the frames it has while the program runs
    lw   sp, 0(t1)
    addi sp, sp, -64
    la   t1, mon_in
    li   t2, 1
    sw   t2, 0(t1)
    sw   s1, 0(sp)                      ; h: the reason and the pc
    lw   t1, 128(t0)
    sw   t1, 4(sp)
    li   a0, 'h'
    mv   a1, sp
    li   a2, 8
    call send_packet
    call flush

; the packets while the program stands
mon_loop:
    li   a0, 0
    call read_packet
    beqz a0, mon_do
    li   t0, 1
    beq  a0, t0, mon_loop               ; a second without a packet
    la   a0, e_packet
    call send_err
    j    mon_loop
mon_do:
    li   t0, PKT
    lbu  t1, 1(t0)                      ; the command
    lbu  s0, 2(t0)
    lbu  t2, 3(t0)
    slli t2, t2, 8
    or   s0, s0, t2                     ; the length of the data
    li   t2, 'r'
    beq  t1, t2, mon_r
    li   t2, 'w'
    beq  t1, t2, mon_w
    li   t2, 'm'
    beq  t1, t2, mon_m
    li   t2, 'v'
    beq  t1, t2, mon_v
    li   t2, 'c'
    beq  t1, t2, mon_c
    li   t2, 'k'
    beq  t1, t2, mon_k
    li   t2, 'P'
    beq  t1, t2, mon_p
    la   a0, e_unknown
    call send_err
    j    mon_loop

; r: d with x0 .. x31, pc
mon_r:
    li   a0, 'd'
    la   a1, mon_regs
    li   a2, 132
    call send_packet
    j    mon_loop

; w: the registers (x0 stays 0)
mon_w:
    li   t0, 132
    bne  s0, t0, mon_size
    li   t0, PKT + 8                    ; (x1 .. x31 and the pc behind x0)
    la   t1, mon_regs
    addi t1, t1, 4
    li   t2, 32
mw_word:
    lbu  t3, 0(t0)
    lbu  t4, 1(t0)
    slli t4, t4, 8
    or   t3, t3, t4
    lbu  t4, 2(t0)
    slli t4, t4, 16
    or   t3, t3, t4
    lbu  t4, 3(t0)
    slli t4, t4, 24
    or   t3, t3, t4
    sw   t3, 0(t1)
    addi t0, t0, 4
    addi t1, t1, 4
    addi t2, t2, -1
    bnez t2, mw_word
    call send_ok
    j    mon_loop

; m addr count: d with the bytes
mon_m:
    li   t0, 8
    bne  s0, t0, mon_size
    li   t0, PKT
    lw   a0, 4(t0)
    lw   a1, 8(t0)
    li   t1, 1024
    bltu t1, a1, mon_where
    call mon_place
    beqz a0, mon_where
    mv   a1, a0
    li   t0, PKT
    lw   a2, 8(t0)
    li   a0, 'd'
    call send_packet
    j    mon_loop

; v addr bytes: into the RAM, then the instructions anew (fence.i)
mon_v:
    li   t0, 5
    bltu s0, t0, mon_size
    li   t0, PKT
    lw   a0, 4(t0)
    addi a1, s0, -4
    call mon_place
    beqz a0, mon_where
    li   t0, PKT + 8
    addi t1, s0, -4
mv_byte:
    lbu  t2, 0(t0)
    sb   t2, 0(a0)
    addi t0, t0, 1
    addi a0, a0, 1
    addi t1, t1, -1
    bnez t1, mv_byte
    fence.i
    call send_ok
    j    mon_loop

; c: k, the registers back, the program goes on at the pc (behind an ebreak of its own: 4 bytes, c.ebreak 2)
mon_c:
    call send_ok
    call flush
    la   t0, mon_in
    sw   zero, 0(t0)
    la   t0, mon_regs
    lw   t1, 128(t0)
    li   t2, MON_IRAM                   ; (an ebreak of the program only in the IRAM: not in the ROM)
    bltu t1, t2, mc_go
    li   t2, MON_IEND
    bgeu t1, t2, mc_go
    li   t2, MON_ALIAS                  ; the instruction through the data bus
    sub  t3, t1, t2
    lhu  t4, 0(t3)
    li   t5, 0x9002                     ; c.ebreak
    bne  t4, t5, mc_full
    addi t1, t1, 2
    j    mc_go
mc_full:
    li   t5, 0x0073                     ; ebreak: 0x00100073
    bne  t4, t5, mc_go
    lhu  t4, 2(t3)
    li   t5, 0x0010
    bne  t4, t5, mc_go
    addi t1, t1, 4
mc_go:
    csrw mepc, t1
    lw   t1, 132(t0)
    csrw mstatus, t1
    lw   ra, 4(t0)
    lw   sp, 8(t0)
    lw   gp, 12(t0)
    lw   tp, 16(t0)
    lw   t1, 24(t0)
    lw   t2, 28(t0)
    lw   s0, 32(t0)
    lw   s1, 36(t0)
    lw   a0, 40(t0)
    lw   a1, 44(t0)
    lw   a2, 48(t0)
    lw   a3, 52(t0)
    lw   a4, 56(t0)
    lw   a5, 60(t0)
    lw   a6, 64(t0)
    lw   a7, 68(t0)
    lw   s2, 72(t0)
    lw   s3, 76(t0)
    lw   s4, 80(t0)
    lw   s5, 84(t0)
    lw   s6, 88(t0)
    lw   s7, 92(t0)
    lw   s8, 96(t0)
    lw   s9, 100(t0)
    lw   s10, 104(t0)
    lw   s11, 108(t0)
    lw   t3, 112(t0)
    lw   t4, 116(t0)
    lw   t5, 120(t0)
    lw   t6, 124(t0)
    lw   t0, 20(t0)
    mret

; k: k, the program ends as by Ctrl+C (re_key in the machine mode, the interrupts off; re_back says x)
mon_k:
    call send_ok
    call flush
    la   t0, mon_in
    sw   zero, 0(t0)
    la   t0, re_key
    csrw mepc, t0
    li   t0, 0x80                       ; MPIE 0
    csrc mstatus, t0
    li   t0, 0x1800                     ; MPP 3
    csrs mstatus, t0
    mret

mon_p:
    call pk_version
    j    mon_loop

mon_size:
    la   a0, e_size
    call send_err
    j    mon_loop

mon_where:
    la   a0, e_mon_where
    call send_err
    j    mon_loop

; mon_place(addr, n): the address to read or write the n bytes at addr (the IRAM through its data bus), 0 when they
; are not in the RAM of m and v
mon_place:
    add  t0, a0, a1
    li   t1, MON_IRAM
    bltu a0, t1, mpl_dram
    li   t1, MON_IEND
    bltu t1, t0, mpl_no
    li   t1, MON_ALIAS
    sub  a0, a0, t1
    ret
mpl_dram:
    li   t1, MON_DRAM
    bltu a0, t1, mpl_no
    li   t1, MON_DEND
    bltu t1, t0, mpl_no
    ret
mpl_no:
    li   a0, 0
    ret
