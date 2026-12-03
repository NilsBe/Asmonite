; if / else / endif on Windows on ARM, 64 bit (.arch arm64, PE32+).
; Assemble: asmoc if_arm64.asm
; asmoc turns each if into a compare and a conditional branch. Every block that
; runs prints a line and adds its number: 1 + 2 + 4 + 8 + 16 = 31 is printed
; at the end and is the exit code, so each bit tells which block ran.
; A plain number gets its # by itself (if w20 == 5).
; The values are kept in w19..w22: printf may change x0..x17, not x19..x28.

.format pe console
.arch arm64
.import msvcrt.dll printf, exit

.code
start:
  stp x29, x30, [sp, #-16]!
  mov w19, #0                ; the sum
  mov w20, #5
  mov w21, #4

  if w20 == 5                ; cmp w20, #5 / b.ne
    add w19, w19, #1
    adrp x0, t_equal
    add x0, x0, :lo12:t_equal
    bl say
  endif

  if signed w20 < 3          ; cmp w20, #3 / b.ge: not true, the else runs
    add w19, w19, #100
    adrp x0, t_less
    add x0, x0, :lo12:t_less
    bl say
  else
    add w19, w19, #2
    adrp x0, t_else
    add x0, x0, :lo12:t_else
    bl say
  endif

  mov w22, #-1               ; 0xFFFFFFFF
  if unsigned w22 > w20      ; as an unsigned number it is the biggest: b.ls
    add w19, w19, #4
    adrp x0, t_unsigned
    add x0, x0, :lo12:t_unsigned
    bl say
  endif
  if signed w22 < w20        ; as a signed number it is -1: b.ge
    add w19, w19, #8
    adrp x0, t_signed
    add x0, x0, :lo12:t_signed
    bl say
  endif

  if w20 & w21               ; tst w20, w21 / b.eq: bit 2 of 5 is set
    add w19, w19, #16
    adrp x0, t_bit
    add x0, x0, :lo12:t_bit
    bl say
  endif

  adrp x0, t_sum
  add x0, x0, :lo12:t_sum
  mov w1, w19                ; the second argument of printf in x1
  bl say
  mov w0, w19                ; the exit code
  adrp x16, exit
  ldr x16, [x16, :lo12:exit]
  blr x16

; say: printf with the text in x0 (and a number in x1)
say:
  stp x29, x30, [sp, #-16]!  ; blr changes x30, the way back
  adrp x16, printf
  ldr x16, [x16, :lo12:printf]
  blr x16
  ldp x29, x30, [sp], #16
  ret

.data
t_equal    db '5 == 5: +1', 10, 0
t_less     db '5 < 3: +100', 10, 0
t_else     db '5 < 3 is not true, the else: +2', 10, 0
t_unsigned db '0xFFFFFFFF > 5 unsigned: +4', 10, 0
t_signed   db '0xFFFFFFFF < 5 signed (it is -1): +8', 10, 0
t_bit      db '5 & 4 is not 0: +16', 10, 0
t_sum      db 'sum: %d (the exit code)', 10, 0
