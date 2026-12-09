<p align="center">
  <img src="safe-c-docs/assets/logo-c.svg" alt="Safe C" width="96">
  <img src="safe-c-docs/assets/logo-cxx.svg" alt="Safe C++" width="96">
</p>

# Safe C and Safe C++

**C and C++ with compile-time memory safety guarantees as strong as Rust.** *[Online playground](https://safe-c-project.github.io/)*

**Goal:** if `safecc` or `safec++` compiles it, it is as safe Rust.

**Status:** alpha, ready for testing

*Note: This project is very different from [Fil-C](https://fil-c.org). [Learn more](#compared-to-fil-c).*

<p align="center">
  <img src="safe-c-docs/assets/error-c.svg" alt="safecc rejects reading score after free(score); clang -Wall -Wextra gives no warning" width="640">
  <br>
  <img src="safe-c-docs/assets/error-cxx.svg" alt="safec++ rejects using a reference into a vector after push_back; clang++ -Wall -Wextra gives no warning" width="640">
</p>

**Features**
* ✅ Memory safety checked at compile time
* ✅ Unsafe code marked with `__unsafe`
* ✅ AI-friendly: errors say what to write instead
* ✅ Adopt one file at a time
* ✅ Check-only mode: keep your existing toolchain
* ✅ ABI compatible with C and C++ ([details](#adopting))
* ✅ No runtime cost except bounds checks, as in Rust

**User Feedback**

*"Super cool"*<br>
Filip Pizło, creator of Fil-C, on Safe C ([post](https://x.com/filpizlo/status/2128330301906796618))

*"I think this is very very promising and I found some problems in our code!... We already run clang-tidy, Coverity, SonarQube and ASan/TSan/UBSan … safec++ adds [a]nother layer that we can use
without changing our shipping builds."*<br>
[Martin Webrant](https://github.com/safe-c-project/safe-c/issues/79#issuecomment-7514944132), running `safec++` on his team's C++ codebase

## Table of contents

- **[Overview](#overview)**
- **[How it works](#how-it-works)**
- **[How to try it](#how-to-try-it)**
- **[Tutorial](#tutorial)**
- **[Write this, not that](#write-this-not-that)**
- **[Motivation](#motivation)**
- **[Google's definition of memory safety](#googles-definition-of-memory-safety)**
- **[Comparison](#comparison)**
- **[Related work](#related-work)**
- **[Adopting](#adopting)**
- **[Performance](#performance)**
- **[Evidence](#evidence)**
- **[FAQ](#faq)**
- **[Report a memory safety bug](#report-a-memory-safety-bug)**
- **[Docs](#docs)**

## Overview

Safe C and Safe C++ are an opinionated fork of Clang: advanced dataflow analysis and Clang-specific attributes that
enable compile-time checks as strong as Rust's.

<p align="center">
  <a href="safe-c-docs/assets/spectrum.svg"><img src="safe-c-docs/assets/spectrum.svg" alt="Where Safe C and Safe C++ fit: memory safety the compiler enforces against what the language lets you say about memory. C says nothing about owners and checks nothing; C++ has owners but nothing checks them. Adding ownership, borrows, bounds and locks moves C up to Safe C; removing the unsafe parts and adding lifetime annotations moves C++ up to Safe C++. Both land next to Rust: they check the same kinds of bugs, and Rust can still say a little more, such as one borrow outliving another." width="760"></a>
</p>

C is not memory safe: it compiles use after free, double free, out-of-bounds access, null dereference and data races
without complaint. Safe C adds compiler-specific attributes (such as `_Owned`, `_Take` and `_View`) that let the code
express ownership. This in turn lets the compiler enforce memory safety guarantees at compile time, without breaking
compatibility with standard C and other compilers: `safec.h` defines the attributes away everywhere else.

C++ is not memory safe either. It has better tools (`std::unique_ptr`, RAII, containers), but references, iterators
and views still dangle and moved-from objects can still be used; avoiding that relies on best practices and review.
Safe C++ (`-fsafe-cxx`) accepts only the subset of C++ it can prove safe. Where plain C++ cannot say how long a borrow
lives, such as a struct that stores references or views, it adds Clang-specific lifetime attributes
(`[[clang::lifetime_params]]`, `[[clang::lifetime]]`, `[[clang::lifetimes]]`) next to upstream Clang's
`[[clang::lifetimebound]]` and `[[gsl::Pointer]]`.

Both approaches are tailored to their language, but the result is the same: a sufficiently expressive language with a
sufficiently strict compiler to rule out these bugs at compile time. What cannot be proven there, such as bounds, is
checked at run time, as in Rust.

| | Safe C (`safecc`, `-fsafe-c`) | Safe C++ (`safec++`, `-fsafe-cxx`) |
|---|---|---|
| Ownership | new annotations: `_Owned`, `_Take`, `struct _View`, ... | C++'s own: `std::unique_ptr`, containers, `std::move` |
| What makes it strict | a borrow checker (on ClangIR) and null checks on `_Nullable` | a borrow checker: Clang's lifetime analysis (from Google) in a strict mode, extended with invalidation, overlap and thread rules and lifetime attributes for stored borrows; plus an allowlist of language features and library calls |
| Bounds | Apple's `-fbounds-safety`: proven at compile time, or checked at run time | mostly by construction at compile time: no pointer arithmetic or C arrays, and a range is one container's `begin()`/`end()`; then libc++'s bounded iterators and hardening check what is left at run time |
| What you change | add annotations | keep the file inside the allowed subset (no `new`, pointer arithmetic, unions, ...) |
| Escape hatch | `__unsafe` | `__unsafe` |

## How it works

Safe C and Safe C++ are one fork of Clang with a flag each: `-fsafe-c` (`safecc`) and `-fsafe-cxx` (`safec++`). Code it
cannot prove safe does not compile, or stops at run time instead of corrupting memory. A program that gets past the compiler and still has one of the bugs above is a
bug in Safe C, not in the program. We call it a hole, and closing it is the top priority. That is the same promise
safe Rust makes; Rust has had far more years and far more people trying to break it, and Safe C is new.

Code that calls a C library is only as safe as that library's contract: the types files in
[safe-c-types](safe-c-types) say what each function frees, how big each buffer is and what a result points to, and the
compiler believes them, the way Rust believes its `-sys` bindings. They are reviewed and tested like the compiler, but
a wrong contract is a hole the compiler cannot see. How each class of bug is closed: [protection](safe-c-docs/protection.md).

### Safe C: what it adds

C has no words for who frees a pointer, how long a borrow lasts or which lock guards data. Safe C adds them as keywords
(macros for attributes, so the file is still C to any other compiler), and the compiler checks every use:

| Keyword | What it says |
|---|---|
| `T *_Owned` | this pointer frees its target; it is moved, never copied |
| `_Take(place)` | move an owner out of a field or global, leaving null |
| `_Noescape` | on a parameter: the function does not keep the pointer past the call |
| `T *_Static` | points only at string literals, globals or functions, so it never dangles |
| `struct _View` | a struct holding borrows: lives in locals and parameters, and ends with what it borrows |
| `_Until_next_call` | a result valid only until the next call into the library, as `getenv`'s is |
| `T *_Nullable` | may be null, and is checked before use; every other pointer is never null |
| `__counted_by(n)` | points to `n` elements, checked at every index |
| `_Tagged_by(f)`, `_When(V)` | a union whose live member is named by field `f` |
| `_Guarded_by(m)`, `_Requires(m)` | data used only while holding lock `m` |
| `_Send` | an owner that can move to another thread, because it owns everything it reaches |
| `__unsafe` | a block or function where the rules are lifted, so it is what to audit |

[Every annotation, with examples](safe-c-docs/annotations.md).

<p align="center">
  <a href="safe-c-docs/assets/safe-c-pieces.svg"><img src="safe-c-docs/assets/safe-c-pieces.svg" alt="safecc (clang -fsafe-c), by kind of safety, with where each piece comes from. Lifetimes: ClangIR from upstream Clang, plus the fork's _Owned pointers and moves, borrows that end when their owner changes, and _Noescape, _Static and _View. Bounds: Apple's -fbounds-safety, locked on. Undefined behavior: UBSan trap mode and zero-initialized locals from upstream Clang, plus the fork's null checks and its rule that no pointer is made from bytes. Threads: Clang's thread safety analysis (_Guarded_by, _Requires) plus _Send. Across files: the fork's library contracts, 71 refused libc functions, a link check and __unsafe." width="900"></a>
</p>

<p align="center">
  <a href="safe-c-docs/assets/safe-c-pipeline.svg"><img src="safe-c-docs/assets/safe-c-pipeline.svg" alt="Safe C compilation flow. 1 parse plain C, the annotations are macros (Clang front end); 2 subset check, unsafe library calls and casts that make pointers are refused (new); 3 ownership check, use after free and double free caught by ownership and borrow rules (ClangIR plus new ownership rules and libc semantics); 4 flow checks: no null dereference, no read before a write, no shared data used without its lock (Clang thread safety analysis plus new null checks). Steps 2 to 4 are where the new compile-time safety guarantees occur. Steps 5 to 7 are optional: check-only mode (-fsyntax-only) stops after step 4 and your own compiler builds the code. 5 hardened build, bounds checks and UB traps compiled in (Apple's -fbounds-safety and UBSan, which cannot be turned off). Link time: 6 link check, files agree on types and contracts (new). Run time: 7 a failed check stops the program at once." width="640"></a>
</p>

### Safe C++

`safec++` (`clang++ -fsafe-cxx`) is the same promise for C++, as an opinionated subset: an allowlist of statements, library
types and library functions, a borrow checker over references, views and iterators, and bounds checked at run time by libc++'s
hardening. Ownership needs no new keywords in C++: `std::unique_ptr` and containers own, references, views and iterators
borrow, `std::move` moves. It checks borrows into containers (a reference into a `std::vector` used after `push_back`, an
iterator after `erase`), use after `std::move`, overlapping arguments, null smart pointers, initialization order and more.

The core borrow rules are proven in Lean ([safe-c-lean/SafeCxx](safe-c-lean/SafeCxx)); thirteen blind
attack rounds and an API generator that builds about 4,800 programs per run have found and closed every hole so far, and the
attacks continue until rounds come back clean. [json11](clang/utils/safe-cxx/ports/json11), a C++ JSON parser, ports with 4.3% of
its lines changed and passes its own tests; [argparse](clang/utils/safe-cxx/ports/argparse) ports with 25% changed, 4 `__unsafe`
functions and identical output, and the port found 172 real hazards in it. To try it: [the Safe C++ guide](safe-c-docs/safe-cxx.md). Checking (`safec++ -fsyntax-only`) works anywhere; a built program's bounds checks are
libc++'s, so building needs libc++ (the macOS default, or `-stdlib=libc++`).

<p align="center">
  <a href="safe-c-docs/assets/safe-cxx-pieces.svg"><img src="safe-c-docs/assets/safe-cxx-pieces.svg" alt="safec++ (clang++ -fsafe-cxx), by kind of safety, with where each piece comes from. Lifetimes: Clang lifetime analysis (Google), lifetimebound and gsl::Owner/Pointer from LLVM, plus the fork's strict mode, invalidation and overlap rules, lifetime parameters and use-after-move checks. Bounds: libc++ hardening and bounded iterators, plus no raw addresses, whole-container ranges, locked on. Undefined behavior: UBSan trap mode and zero-initialized locals, plus refused C++ and checks before dereferencing. Threads: libc++ atomics and mutexes, plus owned thread arguments and rules for shared state. Across files: Apple's API notes, plus std annotations, safe:: headers, a link check, and __unsafe as the code to audit." width="900"></a>
</p>

<p align="center">
  <a href="safe-c-docs/assets/safe-cxx-pipeline.svg"><img src="safe-c-docs/assets/safe-cxx-pipeline.svg" alt="Safe C++ compilation flow. 1 parse plain C++ (Clang front end); 2 subset check, only a verifiably safe subset of C++ is allowed (new subset rules and std allowlist); 3 borrow check, use after free and dangling references caught by a borrow checker (Google lifetime analysis plus new strict mode and std library semantics); 4 flow checks: no use after std::move, no null dereference, no read before a write, no unsafe sharing between threads (new dataflow rules). Steps 2 to 4 are where the new compile-time safety guarantees occur. Steps 5 to 7 are optional: check-only mode (-fsyntax-only) stops after step 4 and your own compiler builds the code. 5 hardened build, bounds checks and UB traps compiled in (libc++ hardening and UBSan, which cannot be turned off). Link time: 6 link check, files agree on lifetime contracts (new). Run time: 7 a failed check stops the program at once." width="640"></a>
</p>


### What is refused

Each refusal is a compile error that says what to write instead. Refused language features and patterns (pointer
arithmetic, casts, unions and the rest) are listed with their errors in [Safe C's rules](safe-c-docs/rules.md#lists)
and [the Safe C++ guide](safe-c-docs/safe-cxx.md#what-is-refused-and-what-to-write-instead).

**Safe C** refuses these C library functions ([why each, and what to use instead](safe-c-docs/library.md)):

`gets`, `strcpy`, `stpcpy`, `strncpy`, `stpncpy`, `strcat`, `strncat`, `sprintf`, `vsprintf`, `wcscpy`, `strtok`, `strtok_r`, `strsep`, `realpath`, `getwd`, `tmpnam`, `tempnam`, `mktemp`, `asctime`, `ctime`, `localtime`, `setlocale`, `setlogmask`, `mbtowc`, `mblen`, `wctomb`, `rand`, `srand`, `random`, `srandom`, `sranddev`, `drand48`, `lrand48`, `mrand48`, `srand48`, `lgamma`, `lgammaf`, `lgammal`, `hcreate`, `hsearch`, `hdestroy`, `gmtime`, `asctime_r`, `ctime_r`, `putenv`, `setenv`, `unsetenv`, `strxfrm`, `setbuf`, `setvbuf`, `setbuffer`, `gethostbyname`, `gethostbyaddr`, `inet_ntoa`, `getlogin`, `ttyname`, `ptsname`, `swab`, `valloc`, `memccpy`, `vfork`, `brk`, `sbrk`, `freopen`, `localeconv`, `setjmp`, `longjmp`, `atoi`, `atol`, `atoll`

**Safe C++** refuses these library functions and calls:

`std::destroy`, `std::destroy_at`, `std::destroy_n`, `std::construct_at`, `std::launder`, `std::addressof`, `std::to_address`,
`std::start_lifetime_as`, `std::uninitialized_copy`, `std::uninitialized_fill`, `std::uninitialized_move` (and their `_n` and
`_construct` forms), `allocate`, `deallocate`, `std::get_temporary_buffer`, explicit destructor calls, `std::bit_cast` to or from
a type other than integers, `std::byte`, `float`, `double` or arrays of them, `std::next`, `std::prev` and `std::advance` on unchecked iterators, `data()`, `begin()` and `end()` that
return raw pointers, indexing `std::unique_ptr<T[]>`, and any C or library function given a raw pointer other than a string
literal or `c_str()` (so `memcpy`, `strlen(&c)`, `std::fill_n(v.data(), ...)`).

## How to try it

**In the browser.** [Try Safe C and Safe C++ in the browser](https://safe-c-project.github.io/): the compiler runs in the page (WebAssembly), and
each example compiles with `-fsafe-c` (or `-fsafe-cxx`) and as plain C (or C++) side by side, with the exact command shown. Safe C++ is checked only, not run.

**Install.** Homebrew (macOS arm64, Linux x86_64 and arm64):

```sh
brew install safe-c-project/tap/safe-c   # first time
brew upgrade safe-c                      # newest release later
safecc --version                         # first line: Safe C <version> (from 0.4.3)
```

Or a release package, without Homebrew: download `safe-c-<platform>.tar.gz` from
[releases](https://github.com/safe-c-project/safe-c/releases) and run `bin/safecc`, or let the install script pick the newest one
(it unpacks into `~/.safe-c` and links `safecc` and `safec++` into `~/.local/bin`; run it again to upgrade):

```sh
curl -fsSL https://raw.githubusercontent.com/safe-c-project/safe-c/main/clang/utils/safe-c/install.sh | sh
```

Either way you get `safecc file.c` (Safe C) and `safec++ file.cpp` (Safe C++). To build from source, and for what each flag
turns on, see [building](safe-c-docs/building.md).

**You do not have to build with it.** `safecc -fsyntax-only file.c` and `safec++ -fsyntax-only file.cpp` check a file
and write nothing: run them in CI and keep building with the compiler you use today. Every compile-time check runs
this way; only the run-time bounds checks need a build with Safe C.

## Tutorial

Ten minutes, one C program and one C++ program. Install first ([How to try it](#how-to-try-it)), or paste each step
into the [playground](https://safe-c-project.github.io/).

### C: who frees it

C has no way to say who frees a pointer. Safe C adds one word, `_Owned`, from `safec.h`:

```c
#include <stdio.h>
#include <stdlib.h>
#include <safec.h>

struct player {
  int score;
};

struct player *_Owned new_player(void) {
  struct player *_Owned p = malloc(sizeof *p);
  if (!p) abort();
  p->score = 0;
  return p;
}

void retire(struct player *_Owned p) {
  free(p);
}

int main(void) {
  struct player *_Owned p = new_player();
  p->score = 42;
  retire(p);
  printf("%d\n", p->score);
  return 0;
}
```

`new_player` hands the memory to its caller, and `retire` takes it and frees it. `safecc player.c` follows the
pointer across both calls:

```
player.c:24:21: error: 'p' is used after it was passed to 'retire' on line 23
```

Swap the last two lines of `main`, so the score is printed before `retire`, and it compiles and prints `42`. Delete the
`retire(p);` line instead and the leak is an error too:

```
player.c:24:3: error: 'p' still owns memory when the function returns; free it first, or give it away
```

### C++: what was moved

C++ already says who owns what (`std::vector`, `std::unique_ptr`, `std::move`), so Safe C++ adds no ownership words.
It checks that the rules are kept:

```cpp
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

int main() {
  std::vector<std::string> names = {"ada", "grace"};
  std::vector<std::string> team = std::move(names);
  std::printf("%zu\n", names.size());
}
```

`clang++ -Wall -Wextra` compiles it without a warning. `safec++ team.cpp`:

```
team.cpp:9:24: error: 'names' is used after it was moved from; assign it a new value first
```

Print `team.size()` instead and it compiles and prints `2`.

### Next

- [Write this, not that](#write-this-not-that): the common bugs, each error, and the fix.
- [Adopting](#adopting): checking a real codebase one file at a time.
- [Rules](safe-c-docs/rules.md): every annotation and what it promises.

## Write this, not that

Safe C and Safe C++ guide you to correct, safe programs: doing something unsafe is hard, and doing the right thing is
easy. Each refused example below is a real error from the compiler, and each fix compiles.

### C

**Use after free**
```c
#include <stdlib.h>
int main(void) {
  char *_Owned buf = malloc(16);
  if (!buf) return 1;
  free(buf);
  buf[0] = 'x';
  return 0;
}
```
> error: 'buf' is used after it was freed on line 5

Use it before you free it. An `_Owned` pointer cannot be used after `free`.

**Reading past the end**
```c
int sum(int *xs, int n) { ... xs[i] ... }
```
> error: array subscript on single pointer 'xs' must use a constant index of 0 to be in bounds

```c
int sum(const int *__counted_by(n) xs, int n) { ... xs[i] ... }
```
Say how many elements the pointer has. An off-by-one (`i <= n`) then stops the program instead of reading past the end:
> Bounds check failed: indexing above upper bound in 'xs[i]'

**Unbounded string copy**
```c
strcpy(name, "a string that is too long");
```
> error: 'strcpy' is unavailable: unavailable with -fbounds-safety. Use strlcpy instead.

```c
snprintf(name, sizeof name, "%s", "a string that is too long");
```

### C++

**Reference into a vector that grows**
```cpp
int &first = v[0];
v.push_back(4);
return first;
```
> error: 'first' points into 'v', which a later call may move or free before 'first' is used

Take the reference after the `push_back`, or copy the value.

**Returning a view of a local**
```cpp
std::string_view greeting(int n) {
  std::string s = "hello " + std::to_string(n);
  return s;
}
```
> error: stack memory associated with local variable 's' is returned

Return `std::string`.

**Growing a container while looping over it**
```cpp
for (int x : v)
  if (x % 2 == 0) v.push_back(x);
```
> error: the range-for loop's iterator points into 'v', which a later call may move or free before the range-for loop's
> iterator is used

Collect into a second vector, then `v.insert(v.end(), ...)` after the loop.

**Using a moved-from object**
```cpp
auto q = std::move(p);
return *p;
```
> error: 'p' is used after it was moved from; assign it a new value first

## Motivation

- **Avoid the cost and risk of a rewrite.** Rewriting working C or C++ in Rust takes years and brings new bugs.
  Safe C gives the same guarantees to the code you have, a file at a time, and the file stays C (or C++). That
  includes code that cannot move: an embedded target with no Rust toolchain, a codebase too large to port at once,
  a team that knows C.
- **Prepare for a move to Rust.** What a port has to work out (who frees this, how long is this buffer, can this
  be null, which lock guards this) is written in the code as annotations and checked now, so the gap left for the
  port is small.
- **Document a binary interface.** `_Owned`, `__counted_by` and `_Nullable` on a header say what a C ABI actually
  promises, and the compiler holds both sides to it. A Rust or Zig binding of a Safe C header has its ownership and
  sizes already written down.

## Google's definition of memory safety

Google's [Secure by Design: Google's Perspective on Memory
Safety](https://storage.googleapis.com/gweb-research2023-media/pubtools/7665.pdf) (Rebert and Kern, 2024) defines a
language as rigorously memory safe if it "defaults to a well-delineated safe subset" and code in that subset "is
prevented from causing a spatial, temporal, type, or initialization safety violation". It calls a C++ subset like that
"an open research question". Safe C and Safe C++ are built to that definition:

| The paper asks for | Safe C / Safe C++ |
|---|---|
| A safe subset by default | `-fsafe-c` / `-fsafe-cxx` refuse what they cannot check; no flag, pragma or warning setting turns a check off |
| Unsafe code only by explicit opt-in, visible at build time | `__unsafe` blocks and trusted classes, marked in the source; whether a file is checked is set by its compile flag |
| Unsafe code wrapped in APIs that are safe for any caller | `safe::` headers, the Safe C standard library, annotated std and libc headers |
| Spatial safety | `-fbounds-safety` bounds in Safe C; hardened libc++ and bounded iterators in Safe C++, locked on |
| Temporal safety, by compile-time proof as in Rust | ownership and borrow checking at compile time; no garbage collector, no reference counting |
| Type safety: no untagged unions, no `reinterpret_cast` | both refused in Safe C++; in Safe C, no union, cast or `memcpy` turns bytes into a pointer |
| Initialization safety | locals start zeroed; a read before a write is a compile error |

The paper leaves data races out of its definition; Safe C and Safe C++ check them too. The paper's bar is Google's
codebase; the evidence here is [ports](#evidence) of LevelDB, RE2, yaml-cpp, SQLite and zstd, which are much smaller.

## Comparison

| | C | C++ | Rust | Fil-C | Safe C / Safe C++ |
|---|---|---|---|---|---|
| Use after free, double free | unchecked | unchecked (smart pointers help) | compile time | impossible: a garbage collector owns memory | compile time |
| Out of bounds | unchecked | hardened libc++ checks containers; raw pointers unchecked | run time | run time | compile time, or trapped at run time |
| Null dereference | unchecked | unchecked | compile time (`Option`) | run time | compile time (`_Nullable` checked before use) |
| Data races | unchecked | unchecked | compile time (`Send`, `Sync`) | allowed on plain data, cannot break memory | compile time |
| Escape hatch | | | `unsafe` | none | `__unsafe` |
| Runtime | none | none | none | garbage collector, its own libc | none, stock libc |
| Speed | 1x | 1x | about C's | up to about 4x slower | 0.67x to 1.00x of plain C, 0.97x of plain C++ ([performance](#performance)) |
| Existing code | | | rewrite | compiles mostly unchanged | annotate (C), or keep to a subset (C++) |
| Proof | none | none | RustBelt, of a model | | Lean, of a model of each rule |

### Compared to Fil-C

[Fil-C](https://fil-c.org) also makes C and C++ memory safe, but at run time. Safe C does it at compile time.

- **Fil-C** runs existing code mostly unchanged. A garbage collector owns memory and every pointer access is checked
  at run time. Users still find the bugs, in production, but the damage is contained: the program panics instead of
  corrupting memory, where in plain C the same bug is silent corruption or an exploit. The cost is up to about 4x on
  pointer-heavy code. Fil-C also changes the ABI (every pointer carries a capability), so it cannot link with code
  built by other compilers: every library, libc included, must be rebuilt with Fil-C.
- **Safe C and Safe C++** reject use after free, double free, null and data races when they compile, so developers
  find those bugs before users do, and the checks cost nothing at run time. The only run-time checks are bounds checks
  the compiler cannot prove away. There is no collector, and safe files link with any C or C++ code and stock libc.
  Safe C keeps the C ABI unchanged. Safe C++ builds with libc++'s bounded iterators, so a standard iterator carries its
  range: code that passes iterators between Safe C++ files and plain files must use the same libc++ settings
  ([details](safe-c-docs/safe-cxx.md#abi)). The cost moves to the source: annotations in C, staying in the safe subset in C++.

Fil-C fits a large program you want to run safely without touching it. Safe C fits code you maintain.

<details>
<summary>Safe C next to Rust, feature by feature</summary>

| Rust | Safe C |
|---|---|
| `&T` (never null) | `T *` |
| `Option<&T>` | `T *_Nullable`, checked before use |
| `&[T]` | `T *__counted_by(n)` |
| `Box<T>` | `T *_Owned` |
| `Option<Box<T>>`, `Option::take` | `T *_Owned _Nullable`, `_Take(place)` |
| `&mut T` / `&T` | `T *` / `const T *`, for what may be freed or replaced (see below) |
| `&'static T` | `T *_Static` |
| `struct S<'a>` | `struct _View S`: locals and parameters only |
| `*const T` | `T *_Unchecked`, followed only inside `__unsafe` |
| a safe function with an `unsafe` body | `__unsafe` on the function (its ownership is not checked; rejected if the body would pass) |
| `unsafe { }` | `__unsafe { }` (ownership is still checked inside) |
| `enum` with data, `match` | `union _Tagged_by(kind)`, plain data only |
| `Mutex<T>` | `_Guarded_by(lock)` |

**What is different**

- **No lifetime annotations.** Lifetimes are checked, but never written: a borrow lives in a local, a parameter or a
  `_View` struct, and a returned borrow comes from the first borrowed parameter. A function that needs Rust's `'a`
  to say anything else is written another way.
- **Aliasing is allowed, within a thread.** Several mutable pointers to one object are fine. What ends them is a change
  to what the object owns: freeing, taking, replacing, or a call that may. No pointer is shared between threads: a
  thread is given only what it owns, so this aliasing cannot become a data race.
- **Threads** get a job they own (`_Owned`, and `_Send`: no borrows inside it) and reach shared data only under its lock
  (`_Guarded_by`), like Rust's `Send` and `Mutex`. A global any thread could change is an error unless it is `_Thread_local`,
  `_Atomic`, guarded by a lock, `const`, or marked `__unsafe` (Rust's `static mut`).
- **A function that can fail** takes an owner and frees it, or hands it back as its `_Owned` result.
- **No `Drop`**: free it by name. Forgetting to is a compile error; `(void)_Take(p)` lets it go on purpose.
- **No generics, traits or shared ownership** (`Rc`). A graph uses handles ([pool.h](safe-c-std/pool.h)), which
  know when they are stale, or `_Unchecked` pointers followed inside `__unsafe`.
- **Proved in Lean.** All 46 rules are proved sound in small Lean 4 models (what each model leaves out is listed in [safe-c-lean](safe-c-lean)): a program that follows them has no use after free, double
  free, out-of-bounds access or data race; it runs or it traps. That clang enforces them is tested, not proved (as
  with Rust and RustBelt). Coverage, rule by rule: the Lean column of [rules.md](safe-c-docs/rules.md).

</details>

<details>
<summary>Safe C next to Fil-C</summary>

[Fil-C](https://fil-c.org) also makes C memory safe, the other way around: it changes how C runs, not what C you write.

| | Fil-C | Safe C |
|---|---|---|
| Existing code | Compiles mostly unchanged | Needs annotations (`_Owned`, `__counted_by`, ...) and some rewrites |
| When errors are found | At run time: the program panics | At compile time, for ownership, null and races; bounds the compiler cannot prove trap at run time |
| Use after free | Impossible: a garbage collector (FUGC) owns all memory | Rejected at compile time; `free` stays deterministic, no collector |
| Speed | Up to about 4x slower on pointer-heavy code, often much less | 0.97x of C's speed (zlib) to 0.67x (stb_image, a decoder that indexes byte by byte); marking its 7 hottest functions `__unsafe _No_bounds_checks` brings that to 0.81x, and those 7 are then what is left to audit |
| Threads | Racing on a pointer cannot break memory safety, but data races on plain data are allowed | Data races rejected at compile time (`_Guarded_by`, `_Atomic`, owned jobs) |
| Rest of the system | Its own libc and runtime; every C library a program links is built with Fil-C too | Stock libc; one file at a time, and the file stays C for any compiler |
| Platforms | Linux x86_64 | macOS arm64 (tested), Linux builds |

Fil-C is the better fit for running a large existing C program safely today, without touching it. Safe C is for code you
maintain: the mistakes are reported where you write them, with no collector or runtime, and the shipped binary is plain C with checks compiled in.

</details>

## Related work

- **Safe C++** (Sean Baxter, [P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html),
  [safecpp.org](https://safecpp.org/), implemented in [Circle](https://www.circle-lang.org/)) came first and owns the
  name. It makes C++ safe by adding to it: borrows (`T^`), lifetime parameters, relocation, `choice`/`match` and a new
  standard library. `-fsafe-cxx` goes the other way: plain C++ only, rejecting what it cannot check.
  [Addition by addition](https://github.com/safe-c-project/p3390-vs-fsafe-cxx).
- **Profiles** (Stroustrup, Sutter) keep all of C++ and warn where they can. `-fsafe-cxx` keeps a subset and
  guarantees it. Stroustrup's [P1962](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2019/p1962r0.pdf)
  names two ways to handle uncertainty in a design: add "improvements" until everybody feels well served, or "cut until
  there is nothing left to cut and all there is left is principled and fundamental". `-fsafe-cxx` takes the second.
  It adds no syntax and cuts C++ down to what can be checked.
- **Clang's lifetime analysis** (Google) is the engine under the Safe C++ borrow checker; Safe C++ runs it in a strict
  mode and adds invalidation, overlap and thread rules.
- **Apple's `-fbounds-safety`** gives Safe C its bounds: `__counted_by`, `__sized_by` and the other bounds
  annotations, proven at compile time where possible and checked at run time otherwise. Safe C adds ownership,
  borrows, nulls and races on top.
- **libc++'s hardening** (Apple, Google) gives Safe C++ its bounds checks, and its bounded iterators carry their range.
  Safe C++ makes the rest of the library's misuse a compile error.
- **Clang's thread-safety analysis** (Google) is what `_Guarded_by` builds on. Safe C makes it a requirement instead of
  a warning.
- **Checked C** (Microsoft Research, [checkedc.org](https://www.checkedc.org/)): C with checked pointer types and bounds
  declarations, and the 3C tool to convert existing code. It showed bounds checking can be added to real C code
  incrementally. Safe C gets bounds from `-fbounds-safety` attributes instead of new pointer types, and adds checks for
  use after free and data races, which Checked C leaves out.
- **Fil-C** and **Rust**: see [Comparison](#comparison).

## Adopting

Try it on one file and walk away at any point: nothing locks you in.

| | Safe C | Safe C++ |
|---|---|---|
| Opt a file in | build it with `safecc` (`clang -fsafe-c`) | build it with `safec++` (`clang++ -fsafe-cxx`) |
| Check only, keep your compiler | `safecc -fsyntax-only file.c` in CI | `safec++ -fsyntax-only file.cpp` in CI |
| Opt out a block or function | `__unsafe { }`, or `__unsafe` on the function | same |
| Opt out a header not ported yet | `#pragma clang safe_c legacy` at its top | mark its functions `__unsafe`, or call it only from files built without `-fsafe-cxx` |
| Link with other files | same C ABI as plain C | same ABI, when both sides use the same libc++ settings ([details](safe-c-docs/safe-cxx.md#abi)) |
| Walk away | drop the flag; `safec.h` turns Safe C's annotations into nothing for GCC, stock Clang and MSVC (`_Take` needs GNU C) | drop the flag; the file is standard C++, and other compilers ignore the attributes |

Run-time bounds checks need a Safe C build (`safecc`), or libc++ for Safe C++. Clang's own annotations (`_Nullable`,
`__counted_by`, `_Guarded_by`, `_Noescape`) keep working in any Clang; only Safe C's (`_Owned`, `_Take`, `_View`, ...)
depend on this project. [Which annotations are which](safe-c-docs/status.md#which-annotations-mean-something-without-safe-c).

**Lifetimes.** Most lifetimes are never written, like Rust's elided ones: a function's result borrows from its
parameters, and a method's from its object.

```cpp
std::string_view first_word(const std::string& s);

std::string_view w = first_word(std::string("hello world"));
// error: temporary object does not live long enough
```

A struct that stores borrows needs its lifetimes written out, so the compiler can check every use, as with
`struct S<'a>` in Rust:

```cpp
struct [[clang::lifetime_params(key, val)]] Entry {  // borrows with two lifetimes
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
};
[[clang::lifetimes(key = a, val = b)]] Entry make(const std::string& a, const std::string& b);
```

Each lifetime is tracked on its own (when `b` dies, `e.v` is an error and `e.k` is not), and bodies are checked
against their contracts. A class with one lifetime can also be written `[[gsl::Pointer]]`. `std::vector`, `std::optional`,
`std::array`, `std::deque` and `std::span` of views and of these classes are checked too. Not supported yet: maps and
sets of views, containers of containers of views, and outlives constraints between lifetimes.

The order, the four levels a file goes through and the tooling: [adoption](safe-c-docs/adoption.md).

## Performance

Safe C and Safe C++ are mostly compile-time checks, which cost nothing at run time. The only run-time cost is bounds
checks the compiler cannot prove away (libc++'s hardening, in C++), and traps on a few kinds of undefined behavior.

<p align="center">
  <a href="safe-c-docs/assets/speed-safety.svg"><img src="safe-c-docs/assets/speed-safety.svg" alt="Memory safety and speed: Python, TypeScript, Java, Go and Fil-C are memory safe but 1.5 to 100 times slower than C; Rust is safe at 1 to 1.2 times; Safe C++ and Safe C are safe at 1 to 1.09 times, measured on the ports; C and C++ run at C speed unchecked." width="900"></a>
</p>

**Run time.**

- **Everything but bounds: zero.** Ownership, borrows, use after free, double free, null and data races are checked
  at compile time and emit no code.
- **Bounds the compiler proves: zero.** A check proven in range is removed. Checks that stay but are cheap or off the
  hot path cost little: puff 1.00x, json11 0.97x, zlib inflate 0.96x to 0.99x with every access checked.
- **Bounds it cannot prove: it varies.** A check left in a hot loop costs the most. Measured so far: 0.92x to 0.67x of
  plain C's speed (up to 1.5x slower), with stb_image and parson the worst. A hot function can opt out with
  `__unsafe _No_bounds_checks`, which puts it on the audit list: lz4 goes from 0.58x to 1.02x with two such loops.

| Code | Speed | Notes |
|---|---|---|
| zlib inflate | 0.96x to 0.99x | every access checked |
| puff (zlib's reference inflate) | 1.00x | |
| lz4 | 1.00x compress, 1.02x decompress | two audited inner loops in `__unsafe`; fully checked, 0.77x and 0.58x |
| zstd decoder | 0.92x | port paused until it is within 3% |
| zlib deflate | 0.77x to 0.80x | the match search, checked |
| stb_image | 0.67x | 0.81x with its 7 hottest functions marked `__unsafe _No_bounds_checks` |
| parson | about 0.67x parsing | |
| json11 (C++) | 0.97x | parse and print a 4.7 MB file; checks are libc++'s hardening |

**Compile time.** Building with Safe C takes 1.3x to 2.1x as long for C: the ownership checker works on a second
form of each function (ClangIR), and the bounds checks give the optimizer more code. As a checker only, it adds tens of
milliseconds per file. Safe C++ adds 3% to 10%, since its checks run on the syntax tree Clang already has.

| File | Build (`-O2`) | Check only (`-fsyntax-only`) |
|---|---|---|
| cJSON | 2.1x (142 to 304 ms) | 2.5x (30 to 73 ms) |
| parson | 2.1x (205 to 421 ms) | 2.5x (31 to 76 ms) |
| stb_image | 1.5x (0.78 to 1.16 s) | 3.8x (39 to 149 ms) |
| zlib inflate | 1.8x (167 to 295 ms) | 1.5x (25 to 37 ms) |
| zlib deflate | 1.9x (154 to 291 ms) | 1.5x (27 to 42 ms) |
| lz4 | 1.3x (540 to 697 ms) | 1.6x (26 to 40 ms) |
| json11 (C++) | 1.08x (0.77 to 0.83 s) | 1.03x (0.44 to 0.46 s) |
| argparse (C++) | 1.10x (1.85 to 2.04 s) | 1.06x (0.66 to 0.70 s) |

zlib and lz4 are ported with ownership off, so their compile times leave out the ownership checker. Every number compares the
same code built by the same compiler with and without `-fsafe-c` (or `-fsafe-cxx`), on macOS arm64. Measured
2026-12-02, mean of 5 runs, with a release build of the compiler that has assertions on. Run-time numbers and how each
port got there: each port's `PORT.md` in [safe-c-notes/ports](safe-c-notes/ports).

## Evidence

**We can no longer break it.** We have attacked Safe C with blind agent rounds, fuzzing, NIST's Juliet suite and real
CVEs, and we cannot write a program that gets past the compiler and still has one of these bugs. Every hole we ever found
is closed and kept as a test. Now we are asking you to try: [report a memory safety bug](https://github.com/safe-c-project/safe-c/issues/new?template=hole.md).

| Test | Result |
|---|---|
| Real CVEs (Magma benchmark), written as Safe C | 21 of 21 bugs blocked, fixed versions run |
| Programs written to break it (memory) | 10,394, no holes |
| Blind attack rounds on threads | 16 rounds; the last two (about 450 programs) found no holes. Every earlier hole is closed and kept as a test (1,373 programs) |
| Blind attack rounds on memory | 13 rounds; the last (242 programs, single- and two-file) found no holes in the compiler |
| NIST Juliet suite, ported | 8,330 cases, none missed: 645 of 645 rejected at compile time, 7,371 of 7,371 trapped at the bad access |
| Rules proved sound in Lean | 46 of 46, and each model's "not modeled" list audited against the compiler |
| Real C libraries ported | 11 (zlib, lz4, stb_image, parson, cJSON, inih, jsmn, heatshrink, lwrb, minmea, puff) pass their own tests with bounds checks on; ownership checking is not turned on for them yet |
| Real C++ libraries ported | json11 (4.3% of lines changed) passes its own tests; argparse (25% changed, 4 `__unsafe` functions) gives identical output, and the port found 172 real hazards in it |
| Safe C++ proposal (P3390) | 173 examples from the proposal, *Why Safety Profiles Failed* and the std2 tests: no memory error accepted ([comparison](https://github.com/safe-c-project/p3390-vs-fsafe-cxx)) |

Safe C++: the core borrow rules are proved in Lean ([safe-c-lean/SafeCxx](safe-c-lean/SafeCxx)), and every hole found by its rounds and by the API generator is closed and kept as a test (see [Safe C++](#safe-c) above).

## FAQ

### Doesn't `std::unique_ptr` make C++ memory safe?
It makes one owner free its memory exactly once. It does nothing for everything that borrows: a reference, iterator or
`std::string_view` can still outlive what it points into, `p.get()` hands out a raw pointer anyone can keep, a
moved-from `unique_ptr` is null, and `v[i]` is not bounds checked. Those are the bugs Safe C++ rejects.

### Does this add anything over sanitizers?
Sanitizers find a bug only on the paths your tests run, and they slow the program too much to ship with. Safe C checks
every path at compile time, before the program runs. They work well together: keep running ASan and TSan on code
that is not yet under `-fsafe-c` or `-fsafe-cxx`, and inside `__unsafe` blocks.

### How is this different from Fil-C?
[Fil-C](https://fil-c.org) runs existing C and C++ unchanged and makes it safe at run time, with a garbage collector
and checked pointers, at a cost in speed and memory. Safe C asks you to annotate (C) or stay inside a subset (C++), and
in return checks at compile time with no garbage collector. [More](#compared-to-fil-c).

### How is this different from the Safe C++ proposal (P3390)?
P3390 extends C++ with new types and syntax: a borrow reference `T^`, lifetime parameters, relocation and a new
standard library. `-fsafe-cxx` adds no syntax: it accepts the part of today's C++ it can prove safe, and rejects the
rest. [Every P3390 example, compared](https://github.com/safe-c-project/p3390-vs-fsafe-cxx).

### How does it work?
It is a fork of Apple's Clang ([swiftlang/llvm-project](https://github.com/swiftlang/llvm-project)), kept in sync with
LLVM, so it starts with the newest memory safety work in Clang: Apple's `-fbounds-safety`, nullability, thread safety
analysis, and Google's lifetime analysis. Safe C adds ownership annotations and a borrow checker on ClangIR; Safe C++
runs the lifetime analysis in a strict mode and adds invalidation, overlap and thread rules. Each flag also turns the
relevant warnings into errors; under `-fsafe-c` no flag or pragma turns them off. [How it works](#how-it-works).

### Does my code still build with GCC, MSVC or a stock Clang?
Yes. Safe C's annotations are macros from `safec.h` that compile to nothing elsewhere, and Safe C++ code is standard
C++. [Adopting](#adopting).

## Report a memory safety bug

Found one? [Report it with the memory safety bug template](https://github.com/safe-c-project/safe-c/issues/new?template=hole.md). Our own judges are in the repo to check it first:
`clang/utils/safe-c/holes/blind3/judge.sh` (memory) and `clang/utils/safe-c/races/judge.sh` (races) print `HOLE` for one. That is the most useful
thing anyone can do for the project.

## Docs

Both:

- [Status](safe-c-docs/status.md): what is usable today, why we need people to try it, checking without building, and which annotations other compilers also understand
- [Building](safe-c-docs/building.md): the release packages, Homebrew, building from source, and what each flag turns on
- Playground (C and C++): [safe-c-project.github.io](https://safe-c-project.github.io/)

Safe C:

- [Overview](safe-c-docs/overview.md): what the code looks like, results on real CVEs and NIST's Juliet suite, the standard
  library, how to adopt it, and the limits
- [Rules](safe-c-docs/rules.md), [annotations](safe-c-docs/annotations.md), [library types](safe-c-docs/types.md),
  [adoption](safe-c-docs/adoption.md), [examples](safe-c-docs/examples.md)
- [FFmpeg demo](safe-c-notes/demos/ffmpeg): a video thumbnailer against stock, unmodified FFmpeg, and six common FFmpeg
  mistakes it stops (five at compile time, one at run time)

Safe C++:

- [Safe C++ guide](safe-c-docs/safe-cxx.md): the model, what is refused and what to write instead, and how to report a memory safety bug
- [Safe C++ and Circle](https://github.com/safe-c-project/p3390-vs-fsafe-cxx): each addition in Sean Baxter's Safe C++ proposal, what `-fsafe-cxx`
  does instead, and every example from his work run under both
- Ports: [json11](clang/utils/safe-cxx/ports/json11), [argparse](clang/utils/safe-cxx/ports/argparse)

Apache License v2.0 with LLVM Exceptions, like LLVM.
