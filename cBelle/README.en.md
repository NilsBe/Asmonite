# cBelle

A compiler for a subset of C, written in exactly that subset. This file describes the language. `README.md` (in
German) also covers how the compiler is built, how it is tested, its state and what is still open.

## What it is

cBelle is the C compiler of Asmonite, a standalone compiler for a subset of C. It came from the aBelle compiler and
follows the same principle:

- one single source file (`cbelle.c`, about 6900 lines with five back ends),
- written in the language it translates, so it translates itself,
- the finished program as its output, without an assembler and without a linker:

  | Target (`--target`) | Output | Instruction set |
  |---|---|---|
  | `windows-x86` (default) | EXE (PE, 32 bits) for the console or, with `#pragma subsystem windows`, with windows | x86 |
  | `windows-x64` | EXE for Windows x64 (PE32+) | x64 |
  | `windows-arm` | EXE for Windows on ARM with 32 bits (PE32, ARMNT) | Thumb |
  | `windows-arm64` | EXE for Windows on ARM (PE32+) | A64 |
  | `linux-x86` | program for Linux (ELF, 32 bits), linked against the libc | x86 |
  | `linux-x64` | program for Linux on x64 (ELF, 64 bits), linked against the libc | x64 |
  | `linux-arm64` | program for Linux on ARM64 (ELF, 64 bits), linked against the libc | A64 |
  | `linux-arm` | program for Linux on ARM (ELF, armhf: Raspberry Pi), linked against the libc | Thumb |
  | `pico`, `pico2` | image for the RAM from 0x20000000, for the console of the board | Thumb-1 |
  | `esp32`, `esp32s3` | code for the IRAM, data for the DRAM | Xtensa |
  | `esp32c3`, `esp32s31` | one piece from 0x40380000 (C3) or 0x2F000000 (S31) | RISC-V (RV32IM) |

- on request a map for the Asmonite debugger (`--map`).

Usage: `cbelle <file.c> [<program>] [--map <file.map>] [-I <folder>] [--target <target>]`
Without the second name the program is named after the source with `.exe` (no extension for a board and for
Linux). Instead of
`--target`, the source can name its target itself: `#pragma target esp32`.
Exit codes: 0 = ok, 1 = translation error, 2 = usage or file error, 3 = out of memory.
`cbelle --help` (also `-h`, `-?`, `/?`) shows the call, the options and the targets (exit code 0).

## The language

The binding description is the head comment of `cbelle.c`. In short:

- **Types:** `int`, `unsigned`, `char *`, `int *`, `unsigned *`, `struct name *`; `void` for functions without a
  value; on the 64-bit targets also `long long`, `unsigned long long` and their pointers (see `long long` below).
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
- **`long long`** (only `windows-x64`, `windows-arm64`, `linux-x64`, `linux-arm64`): `long long`,
  `unsigned long long` (also `long long int`), `long long *`, `unsigned long long *`; as a local (two slots), a global
  (also with a first value of 64 bits), a parameter, a return value, a field of a `struct`, an array and behind a
  pointer, with every operator, as a condition and as an argument of a function of a DLL or the libc (whole in its
  register: `printf("%lld")`). A field of 8 bytes lies on a multiple of 8 in its `struct`, and the `struct` is
  rounded up to a multiple of 8, as Windows and Linux lay it out (`CONTEXT` and the like). A number that does not fit
  in 32 bits is a `long long` (hex from `0x8000000000000000` on an `unsigned long long`); `LL` and `ULL` behind it
  make it one. Such a number goes with `long long` and `unsigned long long` as a small one goes with `int` and
  `unsigned`. `(long long)i` widens with the sign, `(unsigned long long)u` and a pointer with zeros, `(int)x` keeps the
  low half. On the 32-bit targets and the boards `long long` is an error (a value would need two registers there).
  The debugger of Asmonite shows the values whole. On x64 the operations get the prefix `REX.W`, on ARM64 the bit
  `sf` (the `x` registers); a condition becomes 1 or 0 first (`test rax, rax` / `cmp x0, #0`). `longlong_test.c`
  checks each operation against gcc; the plan is in `plan_long_long.md`.
- **Functions:** are declared above their use. A declared function without a body in the file is imported from a
  DLL: from kernel32.dll (stdcall), or from the DLL of the last line `#pragma import <file> [cdecl]` above it.
  `cdecl` (msvcrt.dll): the caller takes the arguments off the stack; only there is `...` allowed
  (`int printf(char *format, ...);`). A C compiler ignores the unknown `#pragma`.
- **Windows (all four Windows targets):** a function that Windows calls (a window procedure) has `__stdcall`:
  `int __stdcall WndProc(unsigned hwnd, unsigned message, unsigned wparam, unsigned lparam) { ... }`. On x86 Windows
  pushes the arguments from the last to the first, the function takes them off itself (`ret 16`); on x64 they come in
  rcx, rdx, r8, r9 (the function puts them into the room Windows leaves above the return address), it gives rbx back
  and the value with its sign in rax; on ARM64 they come in x0 .. x7 and go onto the stack in front of its frame,
  the value with its sign in x0; on ARM32 in r0 .. r3, the function puts them below the others with `push {r0-r3}`,
  gives r5 back and takes the 16 bytes off at its end. Its name alone is its
  address, an `unsigned` (`wc.lpfnWndProc = WndProc;`); the program itself does not call it (that goes through
  `CallWindowProcA`). `#pragma subsystem windows` makes the EXE a program with windows: Windows starts it without a
  console. Example: `examples\windows_intel\window.c` (menu, input line, button, label); `callback.c` checks
  it (x86 and x64 here, ARM32 with `winarm_check.py` and ARM64 on an ARM computer). On x64 and ARM64 the structures
  of Windows have fields of 8 bytes: the example describes `WNDCLASS` there with a word of its own for each high half
  (`#ifdef _WIN64`).
- **Windows on ARM with 32 bits:** `--target windows-arm` (or `#pragma target windows-arm`) writes an EXE for ARMNT
  (PE32) with the Thumb code of the Picos. Windows on ARM puts it anywhere: each word of the code that holds an address
  is in the base relocations, and the loader moves it. A function of a DLL is called as the Arm ABI wants it (r0 .. r3,
  the others on the stack, sp a multiple of 8; `stdcall` and `cdecl` are the same there). Every jump inside a function
  is a `b.w` of Thumb-2 (a debugger would take a `bl` for a call). Runs on Windows 10 on ARM (Windows 11 from 24H2 on
  runs no ARM32 programs any more). Asmonite compiles with *Project > Target > Windows on ARM (ARM32)* and debugs the
  programs over `asmodbg` on the ARM computer, in the C source like those for ARM64.
- **Windows on ARM64:** `--target windows-arm64` (or `#pragma target windows-arm64`) writes an EXE for ARM64
  (PE32+). `int` and pointers stay 32 bits: the EXE does not tell Windows that it can handle addresses above 2 GB,
  so the program, the stack and the heap stay below. The arguments of a DLL function go in x0 .. x7 (from the ninth
  on the stack), sign-extended to 64 bits. A value on the stack takes 16 bytes (sp stays a multiple of 16). The map
  gives the places relative to the start of the EXE, because Windows loads it anywhere.
- **Windows x64:** `--target windows-x64` (or `#pragma target windows-x64`) writes an EXE for x64 (PE32+), with the
  same model as ARM64: `int` and pointers stay 32 bits, the program, the stack and the heap stay below 2 GB. The code
  is that of x86 where its bytes mean the same on x64; a value on the stack takes 8 bytes, global variables, strings
  and the import table are reached relative to `rip`. The arguments of a DLL function follow the Windows x64
  convention: rcx, rdx, r8, r9 (from the fifth on the stack, 32 bytes of shadow space below them, rsp a multiple of
  16 at the call), sign-extended to 64 bits. The map gives the places relative to the start of the EXE.
- **Linux:** `--target linux-x86`, `linux-x64`, `linux-arm` and `linux-arm64` (or `#pragma target ...`) write an ELF
  program that the dynamic loader of Linux links against the libc. A function without a body comes from `libc.so.6`
  (`int printf(char *format, ...);` without `#pragma import`; another library with `#pragma import libm.so.6`; a `.dll`
  is an error on Linux); each one is `cdecl`. At the end the start calls `exit` of the libc, so buffered output of
  `printf` is written to a file or a pipe too. `linux-x86` takes the code of x86 (32 bits; a 64-bit Linux needs the
  32-bit libc, on Debian and Ubuntu `libc6:i386`), `linux-arm` the Thumb code of the Picos (armhf, on every Raspberry Pi
  from the Pi Zero on; the entry point switches from ARM to Thumb). `linux-x64` takes the code of `windows-x64` in an
  ELF of 64 bits, `linux-arm64` that of `windows-arm64`; `int` and pointers stay 32 bits as there. The program lies at
  its fixed place from 0x400000, and the start calls `mallopt(M_MMAP_MAX, 0)`, so `malloc` takes every block from the
  heap behind the program (below 2 GB, about 1 GB of room); the stack and the libc lie above 4 GB, but cBelle never
  takes the address of a local. Calls of the libc follow the System V ABI on x64 (rdi, rsi, rdx, rcx, r8, r9, `al` = 0),
  the AAPCS64 on ARM64 (x0 .. x7, as on Windows). On ARM64 cbelle asks `mmap` for a place below 2 GB (there is no
  `MAP_32BIT`); not checked on a real ARM64 Linux, only in `qemu-aarch64`. A function that gives a pointer into the data
  of the libc or onto the stack (`getenv`, `strerror`) does not work there. A program gets the console functions with
  `#include "console.c"` and `-I lib\linux -I lib`. The network examples do not run on Linux yet (`wifi.c` and `tcp.c`
  for Linux are missing). Asmonite runs (F9) and debugs these programs in WSL under `qemu-x86_64`, `qemu-i386`,
  `qemu-aarch64` or `qemu-arm` (`#pragma target linux-...` or *Project > Target > Linux ... (in WSL)*); the debugger
  talks to the GDB stub of qemu, the output comes line by line while it runs (plan and state: `plan_linux_debug.md`).
  cbelle itself runs on Linux too: `cbelle
  cbelle.c cbelle_linux --target linux-x86` (`linux-x64`, `linux-arm`, `linux-arm64`) gives a cbelle that translates
  itself there byte for byte the same (`cbelle.c` has a part over kernel32.dll and one over the libc, chosen with
  `#ifdef`). On ARM every jump inside a function is a `bl` (±4 MB; a `b` of Thumb-1 reaches only ±2 KB).
- **Boards:** `#pragma target pico` (or `pico2`, `esp32`, `esp32s3`, `esp32c3`, `esp32s31`, `windows-x86`,
  `windows-x64`, `windows-arm`, `windows-arm64`, `linux-x86`, `linux-x64`, `linux-arm`, `linux-arm64`; `--target`
  likewise) names the system. A board has no DLLs: `#pragma at <address>` above the declaration of a function without a
  body puts it at that address (the functions of the Pico console: `#pragma at 0x20039E20` / `void put_char(int c);`).
  The addresses for each board are in `lib\<board>\console.c`; a program gets them with `#include "console.c"`.
- **`#define` with a value:** `#define PORT 23457`, `#define NAME "asmodbg"`, `#define MASK (A | B)`: from there on
  the name stands for the tokens of its value, as in C (also without brackets: `#define N 1 + 2` makes `N * 3` 7). A
  value may hold another name with a value; strings one behind the other become one. The value goes up to the end of
  the line or to `//`; a `/* */` in the line is skipped. No macros with parameters, no `#undef`; the same `#define`
  twice is allowed, another value for the same name is an error. It costs a program nothing: the lexer puts the
  tokens in, and the code is the same as with the number or string in their place.
- **`const` and `static`:** `const` is left out (`const char *p`, `char *const p`, `(const char *)x`); in C it only
  forbids writing, and cbelle does not check that. `static` in front of a global variable or a function is left out
  (a cBelle program is one file for C); in a function it is an error, because there it would mean "keeps its value"
  (use a global variable above the function for that).
- **`typedef`** (top level): `typedef unsigned DWORD, *LPDWORD;`, `typedef unsigned char BYTE;`,
  `typedef char *LPSTR;`, `typedef struct node NODE;`, `typedef struct node { ... } NODE;`, and without a name of the
  `struct`: `typedef struct { int x, y; } POINT;` (the `struct` is then called `POINT`, in the map and the debugger
  too). The name stands wherever a type may stand: a declaration, a parameter, a return type, a cast `(DWORD)x`,
  `sizeof(POINT)` (the whole `struct`). A `typedef` of another one is allowed (`typedef DWORD WORD32;`), and so is
  the same one twice. Not there: a `typedef` of an array or a function, and a pointer to a pointer (`LPSTR *p`). The
  debugger shows the real type (`unsigned`, not `DWORD`). `unsigned char` is the same as `char` (unsigned in
  cbelle).
- **Switches:** `#define NAME` (without a value), `#ifdef NAME`, `#ifndef NAME`, `#else`, `#endif`, also nested. A
  group the condition leaves out is not read (nor an `#include` or `#pragma` in it); its lines still count. An
  `#ifdef` has its `#endif` in the same file. For the target, cbelle defines `__CBELLE__`, the names gcc and clang
  define for the system (`_WIN32`, `_WIN64`, `__linux__`, `__i386__`, `__x86_64__`,
  `__aarch64__`, `__arm__` for Linux on ARM and the Picos, `__xtensa__`, `__riscv`) and `CBELLE_` with the target in
  capitals (`CBELLE_WINDOWS_X86`, `CBELLE_LINUX_ARM`, `CBELLE_PICO2`, `CBELLE_ESP32S3`). So a `#pragma target`
  stands above the first `#ifdef`.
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
- **Not there:** the preprocessor (except `#include`, `#define`, the switches and `#pragma import`, `target`, `at`,
  `subsystem`; no macro with parameters, no `#undef`, no `#if` or `#elif`), a `typedef` of an array or a function,
  `static` in a function, `goto`,
  the
  comma operator (except in `for`), `sizeof` of a computation (`sizeof(a + 1)`), floating point, `&` of a variable,
  local arrays and `struct` variables, a `struct` as a value (copied, passed, returned), a field of one `char`,
  initialized arrays, assignment as an expression.
- **Stricter than C:**
  - `int` and `unsigned` mix only with a cast, and so does `long long` with `int`, `unsigned` or
    `unsigned long long`. `long` alone is an error (32 bits on Windows, 64 on Linux): `int` or `long long`.
  - A local must not have the name of anything at the top level, nor that of a local that is still alive.
  - Pointer arithmetic only with the pointer first and an `int`: `p + n`, `p - n`, `p += n`, `p++`, `p - q` (the same
    type); `n + p`, and `p + u` with an `unsigned u`, are errors.
  - `?:` wants one type on both sides (a number goes with `int` and `unsigned`, `0` with a pointer). A number on the
    left of the `:` beside a `long long` on the right needs a cast (`c ? (long long)1 : x`).
  - An index is an `int`, also for a `long long` (`p[(int)i]`); `switch` takes no `long long`.
  - A `struct` is declared above its use (a field may point to its own `struct`).
  - Decimal numbers above 2147483647 (on the 64-bit targets: above 9223372036854775807 without `ULL`) and numbers
    with a leading 0 (octal) are rejected.
  - Hex numbers from `0x80000000` on have the type `unsigned`, as in C, and so does a number with `u` or `U` behind
    it (`0xCCu`, `3000000000u`; on the 64-bit targets such a number above 32 bits is an `unsigned long long`). `UL`
    is not there (there is no `long`).
  - Escapes are only `\n \r \t \0 \\ \' \"` and `\x` with exactly two hex digits; no octal (`\0` followed by a digit
    is an error).

## Known weaknesses

- `sizeof` is an `int` in cbelle and an `unsigned` (`size_t`) in C: `-1 < sizeof x` is false in C and true in cbelle.
- A function with a value that ends without `return` is not reported.
- A declaration as the body of `if` or `while` without a block (`if (x) int y = 1;`) is accepted; in C it is not
  valid. (With `do` it is an error.)
- A declared function without a body that kernel32.dll (on Linux: the libc) does not have shows up only when the
  program is loaded.
- Declarations without a body are imported even when they are not used.
- Fixed limits remain: the command line (16 arguments, 4096 characters), file names (1024), the text of a message
  (1024).
- Constant expressions are computed without an overflow check; `INT_MIN / -1` causes a division error while
  translating.
