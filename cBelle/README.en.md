# cBelle

A compiler for a subset of C, written in exactly that subset. This file describes the language. `README.md` (in
German) also covers how the compiler is built, how it is tested, its state and what is still open.

## What it is

cBelle is the C compiler of Asmonite, a standalone compiler for a subset of C. It came from the aBelle compiler and
follows the same principle:

- one single source file (`cbelle.c`, about 5900 lines with five back ends),
- written in the language it translates, so it translates itself,
- the finished program as its output, without an assembler and without a linker:

  | Target (`--target`) | Output | Instruction set |
  |---|---|---|
  | `windows-x86` (default) | console EXE (PE, 32 bits) | x86 |
  | `windows-arm64` | console EXE for Windows on ARM (PE32+) | A64 |
  | `pico`, `pico2` | image for the RAM from 0x20000000, for the console of the board | Thumb-1 |
  | `esp32`, `esp32s3` | code for the IRAM, data for the DRAM | Xtensa |
  | `esp32c3`, `esp32s31` | one piece from 0x40380000 (C3) or 0x2F000000 (S31) | RISC-V (RV32IM) |

- on request a map for the Asmonite debugger (`--map`).

Usage: `cbelle <file.c> [<program>] [--map <file.map>] [-I <folder>] [--target <target>]`
Without the second name the program is named after the source with `.exe` (no extension for a board). Instead of
`--target`, the source can name its target itself: `#pragma target esp32`.
Exit codes: 0 = ok, 1 = translation error, 2 = usage or file error, 3 = out of memory.
`cbelle --help` (also `-h`, `-?`, `/?`) shows the call, the options and the targets (exit code 0).

## The language

The binding description is the head comment of `cbelle.c`. In short:

- **Types:** `int`, `unsigned`, `char *`, `int *`, `unsigned *`, `struct name *`; `void` for functions without a
  value.
- **Top level:** `enum { A = 1, B };`, `int x = 5;`, `char *p;`, `int a[10];`, `unsigned u[4];`, `char text[80];`,
  a pointer with an address (`unsigned *sio = (unsigned *)0xD0000000;`, the registers of a board), functions. Several
  declarators can follow one type, each with its own `*`: `int a, b = 2, *p, c[4];` (at the top level, as locals, in
  the init of `for` and for the fields of a `struct`: `int x, y;`). The map names each variable.
- **`struct`:** `struct node { int value; struct node *next; int counts[3]; char name[8]; };` at the top level. A
  field is an `int`, an `unsigned` or a pointer (also to its own `struct`), or an array of `int`, `unsigned` or
  `char`; each field takes whole 4-byte words, as C lays them out on 32 bits too. Variables (`struct node g;`) and
  arrays (`struct node nodes[10];`) only at the top level, elsewhere a pointer (`struct node *p`, also as a parameter
  and a return value). Access `g.value`, `nodes[i].name[j]`, `p->next->value`, `p[i].value`; on the left of `=` as
  well. `&g`, `&nodes[i]`, `&p->value`, `&text[i]` give the address; `sizeof(struct node)` is a constant. The
  registers of a board can be described as a `struct`: `struct uart *u = (struct uart *)0x60000000;`.
- **Functions:** are declared above their use. A declared function without a body in the file is imported from a
  DLL: from kernel32.dll (stdcall), or from the DLL of the last line `#pragma import <file> [cdecl]` above it.
  `cdecl` (msvcrt.dll): the caller takes the arguments off the stack; only there is `...` allowed
  (`int printf(char *format, ...);`). A C compiler ignores the unknown `#pragma`.
- **Windows on ARM64:** `--target windows-arm64` (or `#pragma target windows-arm64`) writes an EXE for ARM64
  (PE32+). `int` and pointers stay 32 bits: the EXE does not tell Windows that it can handle addresses above 2 GB,
  so the program, the stack and the heap stay below. The arguments of a DLL function go in x0 .. x7 (from the ninth
  on the stack), sign-extended to 64 bits. A value on the stack takes 16 bytes (sp stays a multiple of 16). The map
  gives the places relative to the start of the EXE, because Windows loads it anywhere.
- **Boards:** `#pragma target pico` (or `pico2`, `esp32`, `esp32s3`, `esp32c3`, `esp32s31`, `windows-x86`,
  `windows-arm64`; `--target` likewise) names the system. A board has no DLLs: `#pragma at <address>` above the
  declaration of a function without a body puts it at that address (the functions of the Pico console:
  `#pragma at 0x20039E20` / `void put_char(int c);`). The addresses for each board are in `lib\<board>\console.c`;
  a program gets them with `#include "console.c"`.
- **Statements:** block, `if`/`else`, `while`, `do ... while`, `for` (the init and the step also as a list with
  commas: `for (i = 0, j = n; i < j; i++, j--)`), `switch` with `case` and `default`, `break`, `continue`, `return`,
  a local declaration with or without an initial value, assignment (`=`, `+=` and the others, `++`, `--`) to a
  variable, an element `p[i]`, a field `p->f` or `*p` (also `(*p)++`), a call.
- **Expressions:** `?:`, `|| && | ^ & == != < <= > >= << >> + - * / %`, unary `- ~ ! & *`, the casts `(int)`,
  `(unsigned)`, `(char *)`, `(int *)`, `(unsigned *)`, `(struct name *)`, a call, an index, a field (`.`, `->`),
  `sizeof(type)`, `sizeof x`, numbers (decimal, hex), `'c'`, `"text"`. `*p` is the same as `p[0]`, also in the
  generated code (an error for a `struct name *`: there it is `p->field`; `*p++` is an error, because `++` is a
  statement). Strings one behind the other are one string, as in C (`"abc"` `"def"`, also across lines and with
  comments between them); a `\` at the end of a line inside a string is rejected (C would join the lines).
- **Pointers:** `p + n`, `p - n`, `p += n`, `p++` step by elements (4 bytes each for an `int *`, the size of the
  `struct` for a `struct name *`, 1 for a `char *`); `p - q` of one type is the number of elements between them;
  `<`, `==` and the others compare two pointers of one type.
- **`sizeof x`:** the size of a variable and its chain, as in C: a whole array (`char text[80]`: 80, `int a[10]`:
  40, an array in a `struct` too), an element (`sizeof p[0]`, `sizeof *p`), a field (`sizeof p->name`), a `struct`
  through its pointer. The expression is not computed and makes no code.
- **Not there:** the preprocessor (except `#include` and `#pragma import`, `target`, `at`), `typedef`, `goto`, the
  comma operator (except in `for`), `sizeof` of a computation (`sizeof(a + 1)`), floating point, `&` of a variable,
  local arrays and `struct` variables, a `struct` as a value (copied, passed, returned), a field of one `char`,
  initialized arrays, assignment as an expression.
- **Stricter than C:**
  - `int` and `unsigned` mix only with a cast.
  - A local must not have the name of anything at the top level, nor that of a local that is still alive.
  - Pointer arithmetic only with the pointer first and an `int`: `p + n`, `p - n`, `p += n`, `p++`, `p - q` (the same
    type); `n + p`, and `p + u` with an `unsigned u`, are errors.
  - `?:` wants one type on both sides (a number goes with `int` and `unsigned`, `0` with a pointer).
  - A `struct` is declared above its use (a field may point to its own `struct`).
  - Decimal numbers above 2147483647 and numbers with a leading 0 (octal) are rejected.
  - Hex numbers from `0x80000000` on have the type `unsigned`, as in C.
  - Escapes are only `\n \r \t \0 \\ \' \"` and `\x` with exactly two hex digits; no octal (`\0` followed by a digit
    is an error).

## Known weaknesses

- `sizeof` is an `int` in cbelle and an `unsigned` (`size_t`) in C: `-1 < sizeof x` is false in C and true in cbelle.
- A function with a value that ends without `return` is not reported.
- A declaration as the body of `if` or `while` without a block (`if (x) int y = 1;`) is accepted; in C it is not
  valid. (With `do` it is an error.)
- A declared function without a body that kernel32.dll does not have shows up only when the EXE is loaded.
- Declarations without a body are imported even when they are not used.
- Fixed limits remain: the command line (16 arguments, 4096 characters), file names (1024), the text of a message
  (1024).
- Constant expressions are computed without an overflow check; `INT_MIN / -1` causes a division error while
  translating.
