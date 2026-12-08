<p align="center">
  <img src="safe-c-docs/assets/logo-c.svg" alt="Safe C" width="96">
  <img src="safe-c-docs/assets/logo-cxx.svg" alt="Safe C++" width="144">
</p>

# Safe C and Safe C++

**C and C++ with compile-time memory safety guarantees as strong as Rust.**

[![Release](https://img.shields.io/github/v/release/safe-c-project/safe-c?include_prereleases&label=release)](https://github.com/safe-c-project/safe-c/releases)
[![Homebrew](https://img.shields.io/badge/homebrew-safe--c--project%2Ftap-orange)](#install)
[![Stars](https://img.shields.io/github/stars/safe-c-project/safe-c?style=flat)](https://github.com/safe-c-project/safe-c/stargazers)
[![Real CVEs blocked](https://img.shields.io/badge/real%20CVEs%20blocked-21%20of%2021-brightgreen)](#evidence)
[![NIST Juliet](https://img.shields.io/badge/NIST%20Juliet-8%2C330%20cases%2C%200%20missed-brightgreen)](#evidence)
[![Lean](https://img.shields.io/badge/rules%20proved%20in%20Lean-46%20of%2046-blue)](#evidence)
[![P3390](https://img.shields.io/badge/P3390%20examples-0%20memory%20errors%20accepted-brightgreen)](https://github.com/safe-c-project/p3390-vs-fsafe-cxx)

*[Try it in the online playground](https://safe-c-project.github.io/), nothing to install.*

**Goal:** if `safecc` or `safec++` compiles it, it is as safe as safe Rust: no use after free, double free,
out-of-bounds access, null dereference or data race. It runs, or it stops with a panic message before memory goes wrong.

**Status:** alpha software, ready for testing. `safecc` and `safec++` ship in the release packages and in Homebrew
([status](safe-c-docs/status.md)).

**Not Fil-C.** [Fil-C](https://fil-c.org) makes C and C++ memory safe at run time, with a garbage collector and
checked pointers. Safe C does it at compile time, with no runtime. [How they differ](#compared-to-fil-c).

**What people say**

> "I think this is very very promising and I found some problems in our code! … for our codebase [Fil-C] wasn't
> really an option."
>
> "We already run clang-tidy, Coverity, SonarQube and ASan/TSan/UBSan etc across our C++ codebase. … safec++ adds
> [a]nother layer that we can use without changing our shipping builds. … I've added it opt-in file by file, so new
> code can get strong compile-time safety guarantees without rewriting legacy code or introducing a second language."
>
> [martinwebrant](https://github.com/safe-c-project/safe-c/issues/79#issuecomment-7514944132), running `safec++` on their team's C++ codebase

> "Super cool"
>
> Filip Pizło, creator of Fil-C, on Safe C ([post](https://x.com/filpizlo/status/2128330301906796618))

> **Prior work.** Sean Baxter and Christian Mazakas's [Safe C++ proposal (P3390)](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html),
> built in the [Circle](https://www.circle-lang.org/) compiler, showed that a borrow checker for C++ can work and set the
> bar this project measures its C++ side against. `-fsafe-cxx` takes a different route: plain C++, stock libc++, no new
> syntax. [How the two compare](https://github.com/safe-c-project/p3390-vs-fsafe-cxx), including on Circle's own examples.

- **[Two compilers, one guarantee](#two-compilers-one-guarantee)**
- **[Write this, not that](#write-this-not-that)**: common memory bugs in C and C++, the error each one gets, and the fix.
- **[Motivation](#motivation)**: Rust's safety without the cost and risk of a rewrite, and a codebase ready to port.
- **[Safety guarantees](#safety-guarantees)**
- **[Comparison](#comparison)**: Safe C and Safe C++ next to C, C++, Rust and Fil-C.
- **[Adopting](#adopting)**: one file at a time, and the code still compiles with every other compiler.
- **[Performance](#performance)**: run time and compile time, measured on real libraries.
- **[Evidence](#evidence)**: real CVEs, NIST's Juliet suite, rounds of independent test programs, Lean proofs,
  ported libraries, and every example from the Safe C++ proposal.
- **[Install](#install)**: Homebrew, a release package, or from source.
- **[Playground](#playground)**: try Safe C and Safe C++ in the browser, nothing to install.
- **[Report a memory safety bug](#report-a-memory-safety-bug)**: a program the compiler accepts that still breaks memory.
- **[Docs](#docs)**: rules, annotations, library contracts, building.

## Two compilers, one guarantee

Safe C and Safe C++ are an opinionated fork of Clang: advanced dataflow analysis and Clang-specific attributes that
enable compile-time checks as strong as Rust's.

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

**You do not have to build with it.** `safecc -fsyntax-only file.c` and `safec++ -fsyntax-only file.cpp` check a file
and write nothing: run them in CI and keep building with the compiler you use today. Every compile-time check runs
this way; only the run-time bounds checks need a build with Safe C.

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

## Safety guarantees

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

### Safe C: what it refuses

Some of C is refused outright, each with an error that says what to write instead.

**C library functions** that cannot be used safely:

| Function | Why | Use instead |
|---|---|---|
| `gets` | writes a line of any length into the buffer it is given | `fgets` |
| `strcpy`, `strcat`, `sprintf` | write text of any length into the buffer they are given | `snprintf`, `strlcpy`, `strlcat` |
| `strtok` | writes into the string and remembers it between calls | `strcspn`, or `str_before` and `str_after` (text.h) |
| `rand`, `localtime`, `strerror` | share one generator, struct or buffer with every thread | `arc4random`, `localtime_r`, `perror` |
| `tmpnam`, `mktemp` | name a file that another program may create first | `mkstemp` |

<details>
<summary>Every function that is an error</summary>

`gets`, `strcpy`, `stpcpy`, `strncpy`, `stpncpy`, `strcat`, `strncat`, `sprintf`, `vsprintf`, `wcscpy`, `strtok`, `strtok_r`, `strsep`, `realpath`, `getwd`, `tmpnam`, `tempnam`, `mktemp`, `asctime`, `ctime`, `localtime`, `setlocale`, `setlogmask`, `mbtowc`, `mblen`, `wctomb`, `rand`, `srand`, `random`, `srandom`, `sranddev`, `drand48`, `lrand48`, `mrand48`, `srand48`, `lgamma`, `lgammaf`, `lgammal`, `hcreate`, `hsearch`, `hdestroy`, `gmtime`, `asctime_r`, `ctime_r`, `putenv`, `setenv`, `unsetenv`, `strxfrm`, `setbuf`, `setvbuf`, `setbuffer`, `gethostbyname`, `gethostbyaddr`, `inet_ntoa`, `getlogin`, `ttyname`, `ptsname`, `swab`, `valloc`, `memccpy`, `vfork`, `brk`, `sbrk`, `freopen`, `localeconv`, `setjmp`, `longjmp`, `atoi`, `atol`, `atoll`

The reason and the replacement for each are in [library functions](safe-c-docs/library.md).
</details>

**Patterns and operations:**

| Refused | Why |
|---|---|
| An integer cast to a pointer, such as `(int *)(intptr_t)0xabcdef` | it makes up an address that no bounds or lifetime check can follow; keep the pointer, or an index into its array |
| `alloca` with a size known only at run time | its size is checked only when it is a constant |
| Apple blocks | what a block captures may be gone when it runs |
| Compiler builtins such as `__builtin_memcpy` | they access memory with no check; the library function they stand for is checked |
| `restrict` | it promises nothing else reaches the memory, and nothing checks that |
| `printf` with `%n`, a format that is not a literal, or `%s` on a buffer with no terminator | the format decides what memory is read or written |
| A union that holds a pointer, tagged or not | another member's bytes could be read as the pointer; a struct with one nullable field per member does the job |
| A global any thread can change | two threads could race on it; make it `_Thread_local`, `_Atomic`, `_Guarded_by(lock)` or `const` |
| A `constructor` function, unless marked `__unsafe` | it runs before `main`, before the startup checks Safe C relies on |
| A `#pragma` or attribute Safe C has no rule for | it may change what names or memory mean |

[All 109 errors, with their messages](safe-c-docs/rules.md#lists).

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
libc++'s, so building needs libc++ (the macOS default, or `-stdlib=libc++`). These are refused:

| Refused | Use instead |
|---|---|
| `new`, `delete` | `std::make_unique`, `std::make_shared`, a container |
| `reinterpret_cast`, `const_cast`, C-style pointer casts, `static_cast` down a class hierarchy | `dynamic_cast`, `std::bit_cast` on plain data |
| Pointer arithmetic, `&`, indexing a raw pointer or C array | references, `std::array`, `std::vector`, `std::span` |
| Unions, `mutable` | `std::variant`; const methods that change nothing |
| A field, local or return value of a class that holds a borrow (`tuple<int&>`, `optional<string_view>`, `vector<string_view>`), or a `std::function` or `std::any` holding one | an owning type, or the reference or view in a variable of its own |
| A lambda that borrows and can outlive the call | capture by value, or pass it straight to a standard algorithm |
| Changing an object through `std::shared_ptr<T>` | `std::shared_ptr<const T>`, or one owner |
| Dereferencing or stepping a map, set, list or deque iterator by hand | `at()`, `contains()`, a range-for loop, a standard algorithm |
| Mutable globals, C varargs, coroutines, throwing a view or iterator | a parameter, a variadic template, a value that owns its data |

<details>
<summary>Library functions refused in Safe C++</summary>

`std::destroy`, `std::destroy_at`, `std::destroy_n`, `std::construct_at`, `std::launder`, `std::addressof`, `std::to_address`,
`std::start_lifetime_as`, `std::uninitialized_copy`, `std::uninitialized_fill`, `std::uninitialized_move` (and their `_n` and
`_construct` forms), `allocate`, `deallocate`, `std::get_temporary_buffer`, explicit destructor calls, `std::bit_cast` to or from
a type holding pointers, `std::next`, `std::prev` and `std::advance` on unchecked iterators, `data()`, `begin()` and `end()` that
return raw pointers, indexing `std::unique_ptr<T[]>`, and any C or library function given a raw pointer other than a string
literal or `c_str()` (so `memcpy`, `strlen(&c)`, `std::fill_n(v.data(), ...)`).
</details>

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
  guarantees it.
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

## Install

Homebrew (macOS arm64, Linux x86_64 and arm64):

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

## Playground

[Try Safe C and Safe C++ in the browser](https://safe-c-project.github.io/): the compiler runs in the page (WebAssembly), and
each example compiles with `-fsafe-c` (or `-fsafe-cxx`) and as plain C (or C++) side by side, with the exact command shown. Safe C++ is checked only, not run.

To install it instead, see [Install](#install).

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
