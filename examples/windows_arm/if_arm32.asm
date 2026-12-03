; if / else / endif on Windows on ARM, 32 bit (.arch thumb: Thumb-2, PE32, machine ARMNT).
; Assemble: asmoc if_arm32.asm
; asmoc turns each if into a compare and a conditional branch. Every block that
; runs prints a line and adds its number: 1 + 2 + 4 + 8 + 16 = 31 is printed
; at the end and is the exit code, so each bit tells which block ran.
; A plain number gets its # by itself (if r5 == 5).
; The values are kept in r4..r7: printf may change r0..r3 and r12, not r4..r11.
; Code, data and imports are in one section, within the reach (4 KB) of adr and ldr.

.format pe console
.arch thumb
.import msvcrt.dll printf, exit

.code
start:
  push {r4, lr}
  movs r4, #0                ; the sum
  movs r5, #5
  movs r6, #4

  if r5 == 5                 ; cmp r5, #5 / bne
    adds r4, r4, #1
    adr r0, t_equal
    bl say
  endif

  if signed r5 < 3           ; cmp r5, #3 / bge: not true, the else runs
    adds r4, r4, #100
    adr r0, t_less
    bl say
  else
    adds r4, r4, #2
    adr r0, t_else
    bl say
  endif

  movs r7, #-1               ; 0xFFFFFFFF (Thumb-2 has it as a constant: movs.w)
  if unsigned r7 > r5        ; as an unsigned number it is the biggest: bls
    adds r4, r4, #4
    adr r0, t_unsigned
    bl say
  endif
  if signed r7 < r5          ; as a signed number it is -1: bge
    adds r4, r4, #8
    adr r0, t_signed
    bl say
  endif

  if r5 & r6                 ; tst r5, r6 / beq: bit 2 of 5 is set
    adds r4, r4, #16
    adr r0, t_bit
    bl say
  endif

  adr r0, t_sum
  mov r1, r4                 ; the second argument of printf in r1
  bl say
  mov r0, r4                 ; the exit code
  ldr r3, exit
  blx r3

; say: printf with the text in r0 (and a number in r1)
say:
  push {r3, lr}              ; bl changes lr, the way back; two registers keep sp at 8 bytes
  ldr r3, printf
  blx r3
  pop {r3, pc}

.data
t_equal    db '5 == 5: +1', 10, 0
t_less     db '5 < 3: +100', 10, 0
t_else     db '5 < 3 is not true, the else: +2', 10, 0
t_unsigned db '0xFFFFFFFF > 5 unsigned: +4', 10, 0
t_signed   db '0xFFFFFFFF < 5 signed (it is -1): +8', 10, 0
t_bit      db '5 & 4 is not 0: +16', 10, 0
t_sum      db 'sum: %d (the exit code)', 10, 0
