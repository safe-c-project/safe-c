# Undefined behavior

The C standard says that some mistakes make a program's behavior undefined: the compiler may assume they never happen,
so the program can do anything after one. Annex J.2 of the C23 standard lists 221 of them. Safe C aims to
give each one of three answers:

- **Compile error.** Safe C refuses the program.
- **Stops at run time.** A check ends the program before the undefined operation.
- **Defined.** The operation has one fixed result, which the notes give.

The last two hold in a program built with `safecc`. If you only check with `-fsyntax-only` and ship with another
compiler, you get the compile errors, and the other entries stay undefined.

Some entries don't have an answer yet. The table says so, and the notes say what is missing.

Code annotated `__unsafe` is not checked. Its author answers for it.

The table is made from small programs that a test compiles and runs, at least one for each entry. They show that Safe C
handles those cases. They don't prove that it handles every case.

<!-- undefined:begin -->
| Answer | Entries |
|---|--:|
| Always a compile error | 153 |
| Some or all cases stop at run time | 17 |
| Some or all cases have a defined result | 35 |
| Not handled yet | 11 |
| Not about a program | 5 |

| # | What is undefined in C | In Safe C | Notes |
|--:|---|---|---|
| 1 | A "shall" of the standard outside a constraint is broken | No program | This entry stands for all the others |
| 2 | The file doesn't end in a newline, or ends inside a comment | Compile error (C rule) | A missing last newline is read as if it were there |
| 3 | `##` pastes together a universal character name | Compile error (C rule) |  |
| 4 | `main` has some other type | Compile error (C rule) |  |
| 5 | Data race | Compile error ([SC0024](errors-c.md#sc0024)) |  |
| 6 | A stray character in the source | Compile error (C rule) |  |
| 7 | An invalid multibyte character in the source | Defined | The bytes are kept as they are |
| 8 | One name is both `static` and external in a file | Compile error (C rule) |  |
| 9 | An object is used after its lifetime | Compile error ([SC0011](errors-c.md#sc0011), [SC0013](errors-c.md#sc0013)) |  |
| 10 | A pointer to an object that is gone is used | Compile error ([SC0001](errors-c.md#sc0001)) |  |
| 11 | An uninitialized local variable is read | Compile error ([SC0018](errors-c.md#sc0018)), defined | What the compiler can't see was never set, such as one field of a struct, reads as zero |
| 12 | A byte pattern that isn't a value of the type is read | Compile error ([SC0038](errors-c.md#sc0038)), stops at run time | A `_Bool` or an enum is stopped where it is used |
| 13 | A store makes such a byte pattern | Compile error ([SC0038](errors-c.md#sc0038)) |  |
| 14 | Two declarations of one thing disagree | Compile error (C rule) |  |
| 15 | A composite type needs the size of an array whose size was never evaluated | Compile error ([SC0034](errors-c.md#sc0034)) |  |
| 16 | A float is converted to an integer it doesn't fit | Defined | It becomes the nearest value the type has, and NaN becomes 0 |
| 17 | A float is converted to a smaller float type it doesn't fit | Defined | It becomes infinity |
| 18 | An lvalue that isn't an object is used | Compile error ([SC0023](errors-c.md#sc0023)) |  |
| 19 | The value of an incomplete type is used | Compile error (C rule) |  |
| 20 | An uninitialized `register` variable is read | Compile error ([SC0018](errors-c.md#sc0018)) |  |
| 21 | The address of a `register` array is taken | Compile error (C rule) |  |
| 22 | The value of a `void` expression is used | Compile error (C rule) |  |
| 23 | A pointer is converted to an integer type that is too small | Defined | The high bits are dropped |
| 24 | A pointer is converted to a type that needs stricter alignment | Compile error ([SC0039](errors-c.md#sc0039)) |  |
| 25 | A function is called through a pointer of another type | Compile error ([SC0038](errors-c.md#sc0038)) |  |
| 26 | A quote without a partner | Compile error (C rule) |  |
| 27 | A keyword is used as a name | Compile error (C rule) |  |
| 28 | A name has a universal character that isn't allowed in names | Compile error (C rule) |  |
| 29 | A name starts with a universal character for a digit | Compile error (C rule) |  |
| 30 | Two names differ only after the characters that count | Defined | Every character of a name counts |
| 31 | `__func__` is declared | Compile error (C rule) |  |
| 32 | A string literal is changed | Compile error ([SC0040](errors-c.md#sc0040)) |  |
| 33 | A header name has a quote, a backslash or a comment in it | Compile error (C rule) | It is the name of a file, like any other |
| 34 | One expression changes an object twice, or changes and reads it, in no fixed order | Compile error ([SC0003](errors-c.md#sc0003)) |  |
| 35 | The result of arithmetic doesn't fit its type | Defined | Signed arithmetic wraps around |
| 36 | Memory is read as another type | Compile error ([SC0038](errors-c.md#sc0038)) |  |
| 37 | A function is called as another type than it was defined with | Compile error ([SC0042](errors-c.md#sc0042)) |  |
| 38 | A member of an atomic struct is accessed | Compile error ([SC0028](errors-c.md#sc0028)) |  |
| 39 | `*` of an invalid pointer | Compile error ([SC0038](errors-c.md#sc0038)) |  |
| 40 | A pointer is converted to a float | Compile error (C rule) |  |
| 41 | Division or remainder by zero | Stops at run time |  |
| 42 | `INT_MIN / -1` or `INT_MIN % -1` | Stops at run time |  |
| 43 | Pointer arithmetic leaves the array | Defined | The pointer keeps its bounds, so using it while it is outside stops the program |
| 44 | The element just past the array is read | Stops at run time |  |
| 45 | Two pointers into different arrays are subtracted | Compile error ([SC0051](errors-c.md#sc0051)), **not handled yet** | Two named arrays are refused, but two pointer parameters aren't |
| 46 | An index is out of range, even if it lands in the same object | Compile error ([SC0032](errors-c.md#sc0032)), stops at run time |  |
| 47 | The difference of two pointers doesn't fit in `ptrdiff_t` | Stops at run time | No object is that big |
| 48 | A shift by a negative amount, or by the width or more | Stops at run time |  |
| 49 | A left shift of a negative number, or one that loses bits | Defined | The bits are shifted, as for an unsigned number |
| 50 | Two pointers into different arrays are compared with `<` | Compile error ([SC0051](errors-c.md#sc0051)) | Two named arrays are refused. Otherwise it compares the addresses |
| 51 | An object is assigned to one that partly overlaps it | **Not handled yet** | Only a `union` or a cast can do this, and a `union` of two structs is accepted |
| 52 | An integer constant expression isn't one | Compile error (C rule) |  |
| 53 | An initializer that must be constant isn't | Compile error (C rule) |  |
| 54 | An arithmetic constant expression isn't one | Compile error (C rule) |  |
| 55 | An address constant reads an object | Compile error ([SC0034](errors-c.md#sc0034)) |  |
| 56 | A local variable has an incomplete type | Compile error (C rule) |  |
| 57 | A function declared in a block has a storage class other than `extern` | Compile error (C rule) |  |
| 58 | A struct without named members | Compile error (C rule) | It has size 0 |
| 59 | A flexible array member is used when there is no room for it | Stops at run time |  |
| 60 | A struct is used that is never completed | Compile error (C rule) |  |
| 61 | A `const` object is changed | Compile error ([SC0040](errors-c.md#sc0040)) |  |
| 62 | A `volatile` object is accessed as if it weren't | Compile error ([SC0040](errors-c.md#sc0040)) |  |
| 63 | A function type has a qualifier | Defined | The qualifier doesn't do anything |
| 64 | Two types that must be compatible are qualified differently | Compile error (C rule) |  |
| 65 | `restrict` is broken: two pointers reach one changed object | Compile error ([SC0011](errors-c.md#sc0011), [SC0017](errors-c.md#sc0017)) |  |
| 66 | A `restrict` pointer is assigned from another one | Compile error ([SC0017](errors-c.md#sc0017)) |  |
| 67 | An `inline` function isn't defined in the file | Compile error ([SC0046](errors-c.md#sc0046)) |  |
| 68 | A `_Noreturn` function returns | Compile error ([SC0052](errors-c.md#sc0052)) |  |
| 69 | Two declarations give one object different alignments | Compile error (C rule) |  |
| 70 | Two files give one object different alignments | **Not handled yet** | The link check doesn't compare alignments |
| 71 | Two pointer types that must be compatible aren't | Compile error (C rule) |  |
| 72 | An array size worked out at run time isn't positive | Compile error ([SC0046](errors-c.md#sc0046)) |  |
| 73 | Two array types that must be compatible have different sizes | Compile error ([SC0034](errors-c.md#sc0034)) |  |
| 74 | An argument has fewer elements than `[static n]` asks for | Compile error ([SC0032](errors-c.md#sc0032)), stops at run time |  |
| 75 | `void` parameter list with a qualifier | Compile error (C rule) |  |
| 76 | Two function types that must be compatible aren't | Compile error (C rule) |  |
| 77 | An inferred type is declared with `*`, `[]` or `()` | Defined | Clang gives it the type it looks like |
| 78 | One inferred declaration has several variables | Compile error (C rule) |  |
| 79 | The value of an unnamed member is used | Defined | It can't be named, so nothing depends on it. A copy copies it |
| 80 | A scalar has more than one initializer | Compile error (C rule) |  |
| 81 | A struct is initialized from something of another type | Compile error (C rule) |  |
| 82 | A struct's initializer doesn't have braces | Compile error (C rule) |  |
| 83 | A function marked `unsequenced` or `reproducible` isn't | Compile error ([SC0047](errors-c.md#sc0047)), defined | Clang doesn't know those two and ignores them, so nothing is assumed. `const` and `pure`, which are the same idea, are checked |
| 84 | An external name is used and isn't defined exactly once | Compile error (C rule) |  |
| 85 | A variadic function is defined without `...` | Compile error (C rule) |  |
| 86 | A function ends without returning a value, and the value is used | Compile error ([SC0052](errors-c.md#sc0052)) |  |
| 87 | A `static` object is declared with an incomplete type | Compile error ([SC0024](errors-c.md#sc0024)) |  |
| 88 | A `#` line that isn't a directive | Compile error (C rule) |  |
| 89 | `defined` comes out of a macro in `#if` | Compile error (C rule) |  |
| 90 | `#include` of something that isn't a header name | Compile error (C rule) |  |
| 91 | `#include` of a name that doesn't start with a letter | Compile error (C rule) | Any file name is allowed |
| 92 | A directive inside the arguments of a macro | Compile error (C rule) |  |
| 93 | `#` makes an invalid string literal | Defined | The last backslash is dropped, with a warning |
| 94 | `##` makes an invalid token | Compile error (C rule) |  |
| 95 | `#line` with a bad number | Compile error (C rule) |  |
| 96 | A `#pragma` documented as undefined | Compile error ([SC0048](errors-c.md#sc0048)) | No `#pragma` is. An unknown one doesn't do anything |
| 97 | `#pragma STDC` in a wrong form | Defined | It doesn't do anything |
| 98 | `defined` or a predefined macro is redefined | Compile error (C rule) |  |
| 99 | A library function copies between objects that overlap | Compile error ([SC0035](errors-c.md#sc0035), [SC0043](errors-c.md#sc0043), C rule), stops at run time |  |
| 100 | A file with a standard header's name is put in the system's header folders | No program | It is about the machine, not the program |
| 101 | A standard header is included inside a declaration | Compile error (C rule) |  |
| 102 | A library function is used without its header | Compile error (C rule) |  |
| 103 | A standard header is included while a macro has a keyword's name | Defined | The header is read with the macro replaced, like any other text |
| 104 | A library function is declared `static` | Defined | It is the program's own function |
| 105 | A reserved name is declared | Compile error ([SC0024](errors-c.md#sc0024), [SC0047](errors-c.md#sc0047), C rule) | A name the library doesn't define is the program's own. One that it does define is refused |
| 106 | A reserved macro is undefined | Compile error ([SC0048](errors-c.md#sc0048)) | Nothing in the checker depends on it |
| 107 | A library function is given an invalid value | Compile error ([SC0023](errors-c.md#sc0023)), defined | `abs(INT_MIN)` is `INT_MIN` |
| 108 | A library function is given an array that is too short | Stops at run time |  |
| 109 | The `assert` macro is removed to call a function | Compile error (C rule) |  |
| 110 | `assert` of a struct | Compile error (C rule) |  |
| 111 | `#pragma STDC FENV_ACCESS` in a wrong place | Compile error (C rule) |  |
| 112 | `isalpha` and the like are given something that isn't a character | Stops at run time |  |
| 113 | `errno` is declared | Compile error ([SC0047](errors-c.md#sc0047)) |  |
| 114 | The rounding mode is changed without `FENV_ACCESS` | Defined | The result is rounded one way or the other |
| 115 | A floating-point exception mask has other bits | Defined | The other bits don't do anything |
| 116 | `fesetexceptflag` with flags that weren't saved | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 117 | `fesetenv` with an environment that wasn't saved | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 118 | The result of `strtol`, `div` and the like doesn't fit | Compile error ([SC0043](errors-c.md#sc0043)), defined | `labs(LONG_MIN)` is `LONG_MIN` |
| 119 | The string from `setlocale` is changed | Compile error ([SC0035](errors-c.md#sc0035)) |  |
| 120 | The string from `setlocale` is used after the next call | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 121 | The struct from `localeconv` is changed | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 122 | `math_errhandling` is declared | Compile error ([SC0048](errors-c.md#sc0048)) | It is the program's own name |
| 123 | `isnan` and the like of something that isn't a float | Compile error (C rule) |  |
| 124 | `setjmp` is declared | Compile error ([SC0048](errors-c.md#sc0048)) |  |
| 125 | `setjmp` is called in the middle of an expression | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 126 | `longjmp` to a function that has returned | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 127 | A local variable is read after `longjmp` | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 128 | `signal` is given something that isn't a handler | Compile error ([SC0029](errors-c.md#sc0029)) |  |
| 129 | The handler of a fault returns | Compile error ([SC0029](errors-c.md#sc0029)) |  |
| 130 | The handler of `SIGFPE`, `SIGILL` or `SIGSEGV` returns | Compile error ([SC0024](errors-c.md#sc0024), [SC0029](errors-c.md#sc0029)) |  |
| 131 | A handler calls `raise` | Compile error ([SC0029](errors-c.md#sc0029)) |  |
| 132 | A handler uses a global that isn't atomic | Compile error ([SC0029](errors-c.md#sc0029)) |  |
| 133 | `errno` is read after a handler's `signal` failed | Compile error ([SC0029](errors-c.md#sc0029)) |  |
| 134 | A handler raises a signal | Compile error ([SC0029](errors-c.md#sc0029)) |  |
| 135 | `signal` in a program with threads | Defined | POSIX defines it |
| 136 | Variable arguments are read without `va_start` | Compile error ([SC0048](errors-c.md#sc0048)) |  |
| 137 | A `va_list` is used after a function it was given to read it | Compile error ([SC0048](errors-c.md#sc0048)) |  |
| 138 | `va_arg` or `va_end` is declared | Compile error (C rule) |  |
| 139 | `va_start` without `va_end` | Compile error ([SC0046](errors-c.md#sc0046)) |  |
| 140 | `va_arg` when there are no more arguments, or as another type | Compile error ([SC0041](errors-c.md#sc0041), [SC0048](errors-c.md#sc0048)) |  |
| 141 | `va_arg` of something that isn't an object type | Compile error ([SC0048](errors-c.md#sc0048)) |  |
| 142 | `0` is passed for `%p` or `%s` | Compile error ([SC0041](errors-c.md#sc0041)) |  |
| 143 | `va_start` twice | Compile error ([SC0046](errors-c.md#sc0046)) |  |
| 144 | `va_start` with bad tokens | Compile error (C rule) |  |
| 145 | The macro of an atomic function is removed | Compile error ([SC0048](errors-c.md#sc0048)) | It is a compiler builtin either way |
| 146 | `offsetof` defines a new type | Defined | The type is defined there |
| 147 | `unreachable()` is reached | Compile error ([SC0047](errors-c.md#sc0047)) |  |
| 148 | A `nullptr_t` object is given other bytes | Compile error ([SC0046](errors-c.md#sc0046)) |  |
| 149 | `offsetof` of a bit-field, or of something that isn't a member | Compile error (C rule) |  |
| 150 | `INT64_C` of a number that is too big | Compile error (C rule) |  |
| 151 | A stream is used for both bytes and wide characters | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 152 | A file is read past the last wide character written | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 153 | A `FILE *` is used after `fclose` | Compile error ([SC0001](errors-c.md#sc0001), [SC0005](errors-c.md#sc0005)) |  |
| 154 | `fflush` of an input stream | Defined | POSIX defines it |
| 155 | `fopen` with a mode that doesn't exist | **Not handled yet** | `fopen` returns null on the systems we test, but nothing checks the mode |
| 156 | A file opened for update is written and then read without anything between | **Not handled yet** | Nothing checks the order |
| 157 | The buffer given to `setvbuf` is used | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 158 | `printf` has too few arguments, or one of the wrong type | Compile error ([SC0041](errors-c.md#sc0041)) |  |
| 159 | A format isn't valid text in the current locale | Defined | `printf` returns an error, or prints the bytes |
| 160 | A precision on a conversion that has none | Compile error ([SC0041](errors-c.md#sc0041)) |  |
| 161 | `*` in a format without its argument | Compile error ([SC0041](errors-c.md#sc0041)) |  |
| 162 | `#` or `0` on a conversion that has none | Compile error ([SC0041](errors-c.md#sc0041)) |  |
| 163 | A length on a conversion that has none | Compile error ([SC0041](errors-c.md#sc0041)) |  |
| 164 | `%s` of text without a terminator | Stops at run time |  |
| 165 | `%n` with a flag or a width | Compile error ([SC0041](errors-c.md#sc0041)) |  |
| 166 | `%5%` instead of `%%` | Defined | It prints a `%` |
| 167 | A conversion that doesn't exist | Compile error ([SC0041](errors-c.md#sc0041)) |  |
| 168 | `printf` prints more than `INT_MAX` characters | Defined | It returns an error |
| 169 | `scanf` stores more than `INT_MAX` items | No program | A call can't have that many arguments |
| 170 | `scanf` reads a number that is too big | Compile error ([SC0041](errors-c.md#sc0041)) |  |
| 171 | `scanf` reads text that is too long for the array | Compile error ([SC0041](errors-c.md#sc0041)) |  |
| 172 | `scanf` with `%ls` reads invalid text | Defined | `scanf` returns an error |
| 173 | `scanf` with `%p` | Compile error ([SC0048](errors-c.md#sc0048)) |  |
| 174 | `vprintf` and the like with a bad `va_list` | Compile error ([SC0041](errors-c.md#sc0041)) |  |
| 175 | The array given to `fgets` is used after an error | Defined | The array keeps what it held, and it was set before the call |
| 176 | `fgets` with a size of 0 | Stops at run time |  |
| 177 | `ftell` after `ungetc` at the start of a file | **Not handled yet** | The position `ftell` returns isn't fixed |
| 178 | `ftell` after `fread` failed | **Not handled yet** | The position `ftell` returns isn't fixed |
| 179 | An element that `fread` read only a part of is used | Defined | The array was set before the call, and any bytes are a valid number |
| 180 | `fseek` to a place that `ftell` didn't return, in a text file | Defined | POSIX defines it |
| 181 | `fsetpos` to a place that `fgetpos` didn't return | **Not handled yet** | The position isn't checked |
| 182 | The result of `malloc(0)` is used | Stops at run time |  |
| 183 | Memory is used after `free` | Compile error ([SC0001](errors-c.md#sc0001)) |  |
| 184 | `free` of something that didn't come from `malloc`, or twice | Compile error ([SC0001](errors-c.md#sc0001), [SC0005](errors-c.md#sc0005)) |  |
| 185 | Memory from `malloc` is read before it is set | Defined | It is zero |
| 186 | The new part of a block from `realloc` is read before it is set | Defined | It is zero |
| 187 | `exit` is called twice | **Not handled yet** | A function given to `atexit` can call `exit` |
| 188 | `longjmp` out of a function given to `atexit` | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 189 | The string from `getenv` is changed | Compile error ([SC0035](errors-c.md#sc0035)) |  |
| 190 | A signal is raised during `quick_exit` | Compile error ([SC0046](errors-c.md#sc0046)) |  |
| 191 | `system` runs a command that does something undefined | No program | It depends on the command |
| 192 | `qsort` or `bsearch` with an invalid pointer and no elements | Defined | Without elements they don't do anything |
| 193 | The comparison given to `qsort` contradicts itself | Compile error ([SC0038](errors-c.md#sc0038), [SC0040](errors-c.md#sc0040)), **not handled yet** | The checker can't prove that a comparison is consistent |
| 194 | `bsearch` of an array that isn't sorted | Compile error ([SC0038](errors-c.md#sc0038)) | It finds an element or returns null |
| 195 | A multibyte conversion goes on after the locale changed | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 196 | A string function goes past the end of an array | Compile error (C rule), stops at run time |  |
| 197 | A string function gets an invalid pointer and length 0 | Compile error ([SC0023](errors-c.md#sc0023)) |  |
| 198 | The array is used after `strftime` or `strxfrm` had too little room | Stops at run time |  |
| 199 | `strtok` in several threads | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 200 | The first `strtok` doesn't have a string | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 201 | The text from `strerror` is used after the next call | Compile error ([SC0024](errors-c.md#sc0024)) |  |
| 202 | A `<tgmath.h>` macro gets an argument that doesn't fit the function | Compile error (C rule) |  |
| 203 | A `<tgmath.h>` macro gets both a decimal and a standard float | Compile error (C rule) | Clang doesn't have decimal floats on these systems |
| 204 | A `<tgmath.h>` macro gets a type that no function takes | Defined | The argument is converted to a type that one does |
| 205 | A `<tgmath.h>` macro gets a complex number for a real function | Compile error (C rule) |  |
| 206 | A `<tgmath.h>` macro gets a decimal float for a complex function | Compile error (C rule) | As above |
| 207 | A `<tgmath.h>` macro gets a standard float for a decimal function | Compile error (C rule) |  |
| 208 | A mutex is locked twice by one thread | Compile error ([SC0026](errors-c.md#sc0026)) |  |
| 209 | `mtx_timedlock` of a mutex without timeouts | No program | MacOS doesn't have `<threads.h>`, and Safe C doesn't have a contract for it |
| 210 | A mutex is unlocked by a thread that doesn't hold it | Compile error ([SC0026](errors-c.md#sc0026)) |  |
| 211 | A thread is joined twice | Compile error ([SC0034](errors-c.md#sc0034)) |  |
| 212 | `tss_create` inside a destructor | Compile error ([SC0024](errors-c.md#sc0024)) |  |
| 213 | A thread-specific key that wasn't created is used | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 214 | The struct from `localtime` is used after its thread ended | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 215 | `asctime` of a date out of range | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 216 | `wprintf` with `%s` of invalid text | Compile error ([SC0041](errors-c.md#sc0041)) |  |
| 217 | `wcstok` is called with the wrong saved pointer | Compile error ([SC0032](errors-c.md#sc0032)) |  |
| 218 | An `mbstate_t` is used for the wrong text | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 219 | `iswalpha` and the like are given something that isn't a wide character | **Not handled yet** | The value isn't checked |
| 220 | `iswctype` after the locale changed | Compile error ([SC0043](errors-c.md#sc0043)) |  |
| 221 | `towctrans` after the locale changed | Compile error ([SC0043](errors-c.md#sc0043)) |  |
<!-- undefined:end -->
