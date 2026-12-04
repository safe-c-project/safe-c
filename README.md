# Safe C and Safe C++

**C and C++ that do not compile if they could use memory after freeing it, run off a buffer, follow a null pointer or
race between threads.**

`safecc` (Safe C) and `safec++` (Safe C++) are one fork of Clang. The goal is the guarantee safe Rust gives, for the C and C++
you already have: if it compiles, it has no use after free, double free, out-of-bounds access, null dereference or data race.
It runs, or it stops with a panic message before memory goes wrong.

**Status:** ready for testing, not yet used in production. Safe C's language is frozen. We need people to try it on real
code and tell us what it gets wrong ([status](safe-c-docs/status.md)).

## What it looks like

A small text editor, with a common mistake: on Enter, it keeps the old line's indent by reading the document through a
view taken before the insert. The insert can move the text.

```c
struct str doc = text_str(&e->doc);
...
case '\n':
  replace(e, e->cursor, 0, STR("\n"));
  size_t was = line_start(doc, e->cursor - 1);
  if (doc.len > 0 && doc.p[was] == '\t')
    replace(e, e->cursor, 0, STR("\t"));
```

Plain C compiles it with no warning, and it edits the wrong bytes (AddressSanitizer: `heap-use-after-free`). Safe C
rejects the same code, for the same reason Rust does:

```
$ safecc edit.c
edit.c:336:18: error: 'doc.p' is passed to 'line_start' after the call to 'replace' on line 335
  336 |     size_t was = line_start(doc, e->cursor - 1);
edit.c:287:20: note: 'doc.p' points into what 'e' owns from here
  287 |   struct str doc = text_str(&e->doc);
edit.c:335:5: note: 'replace' may change what 'e' owns, which can move or free what 'doc.p' points to
  335 |     replace(e, e->cursor, 0, STR("\n"));
edit.c:336:18: note: get 'doc.p' again from 'e' after the call
```

The C, Rust and Safe C versions side by side: [overview](safe-c-docs/overview.md).

## Try it

- **In the browser:** [the playground](https://safe-c-project.github.io/) compiles each example with Safe C and as plain C,
  side by side. Nothing to install.
- **Homebrew** (macOS arm64, Linux x86_64 and arm64):

  ```sh
  brew install safe-c-project/tap/safe-c
  safecc file.c            # Safe C
  safec++ file.cpp         # Safe C++
  ```

- **In CI, next to the compiler you already use:** `safecc -fsyntax-only file.c` checks a file and writes nothing. Keep
  building with GCC, a vendor toolchain or stock Clang; every compile-time check still runs.

Other ways to install (a release package, an install script, from source): [Install](#install).

## Who it is for

- **Code that will not be rewritten.** Rewriting working C or C++ in Rust takes years and brings new bugs. Safe C gives
  the same guarantees to the code you have, a file at a time, and the file stays C (or C++). That includes an embedded
  target with no Rust toolchain, a codebase too large to port at once, and a team that knows C.
- **A team that may move to Rust later.** What a port has to work out (who frees this, how long is this buffer, can this
  be null, which lock guards this) is written in the code as annotations and checked now.
- **A C library with a binary interface.** `_Owned`, `__counted_by` and `_Nullable` on a header say what the interface
  promises, and the compiler holds both sides to it. A Rust or Zig binding of a Safe C header has its ownership and sizes
  already written down.

Nothing locks you in: safe files link with plain C and C++ unchanged (same ABI), and the annotations are macros that
other compilers read as nothing. See [Adopting](#adopting).

## What it costs, and how to turn the run-time checks off

Almost everything is checked at compile time and costs nothing when the program runs: ownership, borrows, use after
free, double free, null and data races emit no code. The one run-time cost is a **bounds check the compiler cannot
prove away** (plus traps on a few kinds of undefined behavior).

**The run-time checks are optional.**

| To | Safe C | Safe C++ |
|---|---|---|
| Have no run-time checks at all | check with `safecc -fsyntax-only` and build with any other compiler | check with `safec++ -fsyntax-only` and build with any other compiler |
| Turn them off in one hot function | mark it `__unsafe _No_bounds_checks` (no run-time bounds, null or integer checks in it), and say in a comment why every access is in bounds | not available: a `safec++` build always uses libc++'s hardened mode |

Either way, the compile-time checks still hold. What you give up is the run-time bounds check, so an index the compiler
could not prove in range is then up to you, as in plain C. A function marked `__unsafe _No_bounds_checks` is searchable,
so it is the list to audit.

Measured cost with every run-time check on, against the same code built without Safe C:

| Code | Speed | Notes |
|---|---|---|
| zlib inflate | 0.96x to 0.99x | every access checked |
| puff (zlib's reference inflate) | 1.00x | |
| lz4 | 1.00x compress, 1.02x decompress | two audited inner loops marked `__unsafe _No_bounds_checks`; with every check on, 0.77x and 0.58x |
| zstd decoder | 0.92x | port paused until it is within 3% |
| zlib deflate | 0.77x to 0.80x | the match search, checked |
| stb_image | 0.67x | 0.81x with its 7 hottest functions marked `__unsafe _No_bounds_checks` |
| parson | about 0.67x parsing | |
| json11 (C++) | 0.97x | parse and print a 4.7 MB file; checks are libc++'s hardening |

Compile time: [Performance](#performance).

## Safety guarantees

Code the compiler cannot prove safe does not compile, or stops at run time instead of corrupting memory. A program that gets
past the compiler and still has one of these bugs is a bug in Safe C, not in the program. We call it a hole, and closing it
is the top priority. That is the same promise safe Rust makes; Rust has had far more years and far more people testing it,
and Safe C is new.

Two things the compiler takes on trust, so they are what to audit:

- **`__unsafe`**: a block or function where the rules are lifted.
- **Library contracts**: the types files in [safe-c-types](safe-c-types) say what each C library function frees, how big
  each buffer is and what a result points to, and the compiler believes them, the way Rust believes its `-sys` bindings.
  A wrong contract is a hole the compiler cannot see.

How each class of bug is closed: [protection](safe-c-docs/protection.md).

## Two compilers, one guarantee

C has no notion of ownership, so Safe C adds it with annotations. C++ already has ownership (`std::unique_ptr`,
containers, `std::move`), so Safe C++ adds none and makes C++ strict instead.

| | Safe C (`safecc`, `-fsafe-c`) | Safe C++ (`safec++`, `-fsafe-cxx`) |
|---|---|---|
| Ownership | new annotations: `_Owned`, `_Take`, `struct _View`, ... | C++'s own: `std::unique_ptr`, containers, `std::move` |
| What makes it strict | a borrow checker (on ClangIR) and null checks on `_Nullable` | an allowlist of language features and library calls, and Clang's lifetime analysis (from Google) in a strict mode |
| Bounds | Apple's `-fbounds-safety`: proven at compile time, or checked at run time | libc++'s hardening, checked at run time |
| What you change | add annotations | keep the file inside the allowed subset (no `new`, pointer arithmetic, unions, ...) |
| Escape hatch | `__unsafe` | `__unsafe` |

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

<details>
<summary>Library functions and patterns Safe C refuses</summary>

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
| `alloca` with a size known only at run time | its size is checked only when it is a constant |
| Apple blocks | what a block captures may be gone when it runs |
| Compiler builtins such as `__builtin_memcpy` | they access memory with no check; the library function they stand for is checked |
| `restrict` | it promises nothing else reaches the memory, and nothing checks that |
| `printf` with `%n`, a format that is not a literal, or `%s` on a buffer with no terminator | the format decides what memory is read or written |
| A union that holds a pointer, tagged or not | another member's bytes could be read as the pointer; a struct with one nullable field per member does the job |
| A global any thread can change | two threads could race on it; make it `_Thread_local`, `_Atomic`, `_Guarded_by(lock)` or `const` |
| A `constructor` function, unless marked `__unsafe` | it runs before `main`, before the startup checks Safe C relies on |
| A `#pragma` or attribute Safe C has no rule for | it may change what names or memory mean |

[Every error, with its message](safe-c-docs/rules.md#lists).

</details>

### Safe C++

`safec++` (`clang++ -fsafe-cxx`) is the same promise for C++, as an opinionated subset: an allowlist of statements, library
types and library functions, a borrow checker over references, views and iterators, and bounds checked at run time by libc++'s
hardening. Ownership needs no new keywords in C++: `std::unique_ptr` and containers own, references, views and iterators
borrow, `std::move` moves. It checks borrows into containers (a reference into a `std::vector` used after `push_back`, an
iterator after `erase`), use after `std::move`, overlapping arguments, null smart pointers, initialization order and more.
To try it: [the Safe C++ guide](safe-c-docs/safe-cxx.md).

<details>
<summary>What Safe C++ refuses</summary>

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

</details>

## Comparison

| | C | C++ | Rust | Fil-C | Safe C / Safe C++ |
|---|---|---|---|---|---|
| Use after free, double free | unchecked | unchecked (smart pointers help) | compile time | impossible: a garbage collector owns memory | compile time |
| Out of bounds | unchecked | hardened libc++ checks containers; raw pointers unchecked | run time, or removed when proven | run time | run time, or removed when proven; can be turned off |
| Null dereference | unchecked | unchecked | compile time (`Option`) | run time | compile time (`_Nullable` checked before use) |
| Data races | unchecked | unchecked | compile time (`Send`, `Sync`) | allowed on plain data, cannot break memory | compile time |
| Escape hatch | | | `unsafe` | none | `__unsafe` |
| Runtime | none | none | none | garbage collector, its own libc | none, stock libc |
| Speed | 1x | 1x | about C's | up to about 4x slower | 0.58x to 1.00x of plain C with every check on, 0.97x of plain C++ ([cost](#what-it-costs-and-how-to-turn-the-run-time-checks-off)) |
| Existing code | | | rewrite | compiles mostly unchanged | annotate (C), or keep to a subset (C++) |
| Proof | none | none | RustBelt, of a model | | Lean, of a model of each rule |

**Compared to Fil-C.** [Fil-C](https://fil-c.org) also makes C and C++ memory safe, at run time: it runs existing code
mostly unchanged, a garbage collector owns memory, and every pointer access is checked. A bug still reaches users, but the
program panics instead of corrupting memory. The cost is up to about 4x on pointer-heavy code, and a new ABI: every library,
libc included, is rebuilt with Fil-C. Safe C finds use after free, null and data races when the code is compiled, with no
collector, no runtime and the same ABI; the cost moves to the source (annotations in C, staying in the subset in C++). Fil-C
fits a large program you want to run safely without touching it. Safe C fits code you maintain.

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

- **No lifetimes.** A borrow lives in a local or a parameter. A returned borrow comes from the first borrowed
  parameter; any other function has to be written another way. Rust needs `'a` for what Safe C rejects.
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

## Adopting

You can try it on one file and walk away at any point.

**Safe C.** `-fsafe-c` is a per-file flag, and safe files link with plain C files unchanged.

- **Most of what it turns on is advice C teams already follow**: no `gets` or `strcpy`, literal format strings,
  `-Wthread-safety`, nullability checks, bounds-checked buffers, trapping instead of undefined behavior on integer
  errors. Safe C makes them errors that no flag or pragma can turn off.
- **Clang's annotations carry no risk.** `_Nullable`, `__counted_by` and the other bounds annotations, `_Guarded_by` and
  the other thread-safety attributes, and `_Noescape` are Clang's own. Apple and Google build and use them (Apple's
  `-fbounds-safety`, `counted_by` in the Linux kernel, Clang's thread-safety analysis), and they keep working in any Clang
  without Safe C.
- **Safe C's own annotations are the one real risk.** `_Owned`, `_Take`, `_Static`, `_Unchecked`, `struct _View`,
  `_Tagged_by`, `_Send`, `_Until_next_call`, `__unsafe` and the rest are read only by Safe C, and they may change, or the
  project may stop. They are macros from one header, [`safec.h`](clang/lib/Headers/safec.h): with GCC, a stock Clang or MSVC
  they compile to nothing, so the file still builds everywhere (except `_Take`, which needs GNU C).
  [Which annotations are which](safe-c-docs/status.md#which-annotations-mean-something-without-safe-c).
- **Code that is not ready** goes in `__unsafe { }`, or its header gets `#pragma clang safe_c legacy`: one searchable
  line per trusted header.

**Safe C++.** Safe C++ is a subset of C++, with no new keywords or types. A file that passes is standard C++ that every C++
compiler builds. The only additions are two attributes stock Clang already reads (`[[gsl::Pointer]]`,
`[[clang::lifetimebound]]`) and `__unsafe`, which other compilers see as an empty macro (one `#define`).

The order, the four levels a file goes through and the tooling: [adoption](safe-c-docs/adoption.md).

## Performance

Run time, and how to turn the run-time checks off: [What it costs](#what-it-costs-and-how-to-turn-the-run-time-checks-off).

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

Every hole found so far is closed and kept as a test. We have not found a program that gets past the current compiler and
still has one of these bugs, which is why we now need people outside the project to try:
[report a hole](https://github.com/safe-c-project/safe-c/issues/new?template=hole.md).

| Test | Result |
|---|---|
| Real CVEs (Magma benchmark), written as Safe C | 21 of 21 bugs blocked, fixed versions run |
| Programs written to break it (memory) | 10,394, no holes |
| Rounds of independent test programs on threads | 16 rounds; the last two (about 450 programs) found no holes. Every earlier hole is closed and kept as a test (1,373 programs) |
| Rounds of independent test programs on memory | 13 rounds; the last (242 programs, single- and two-file) found no holes in the compiler |
| NIST Juliet suite, ported | 8,330 cases, none missed: 645 of 645 rejected at compile time, 7,371 of 7,371 trapped at the bad access |
| Rules proved sound in Lean | 46 of 46, and each model's "not modeled" list audited against the compiler |

Safe C++: the core borrow rules are proved in Lean ([safe-c-lean/SafeCxx](safe-c-lean/SafeCxx)); thirteen rounds of
independent test programs and an API generator that builds about 4,800 programs per run have found holes, and every one is
closed and kept as a test. [json11](clang/utils/safe-cxx/ports/json11), a C++ JSON parser, ports with 4.3% of its lines
changed and passes its own tests; [argparse](clang/utils/safe-cxx/ports/argparse) ports with 25% changed, 4 `__unsafe`
functions and identical output, and the port found 172 real hazards in it.

## Install

Homebrew (macOS arm64, Linux x86_64 and arm64):

```sh
brew install safe-c-project/tap/safe-c   # first time
brew upgrade safe-c                      # newest release later
safecc --version                         # first line: Safe C <version>
```

Or a release package, without Homebrew: download `safe-c-<platform>.tar.gz` from
[releases](https://github.com/safe-c-project/safe-c/releases) and run `bin/safecc`, or let the install script pick the newest one
(it unpacks into `~/.safe-c` and links `safecc` and `safec++` into `~/.local/bin`; run it again to upgrade):

```sh
curl -fsSL https://raw.githubusercontent.com/safe-c-project/safe-c/main/clang/utils/safe-c/install.sh | sh
```

Windows and Intel Macs have no package yet. To build from source, and for what each flag turns on, see
[building](safe-c-docs/building.md). Checking (`-fsyntax-only`) works on any platform the compiler builds on; a Safe C++
build needs libc++ (the macOS default, or `-stdlib=libc++`).

## Report a hole

Found one? [Report it with the hole template](https://github.com/safe-c-project/safe-c/issues/new?template=hole.md). Our own
judges are in the repo to check it first: `clang/utils/safe-c/holes/blind3/judge.sh` (memory) and
`clang/utils/safe-c/races/judge.sh` (races) print `HOLE` for one; for C++, `clang/utils/safe-cxx/holes/judge.sh`. That is the
most useful thing anyone can do for the project.

## Contributing

Fixing holes, crashes and error messages, wrappers, library contracts, ports and proofs are all open. Start with
[AGENTS.md](AGENTS.md) (what is in scope, where the code is, and the gates every change passes) and the issues labelled
[`agent-ready`](https://github.com/safe-c-project/safe-c/issues?q=is%3Aopen+label%3Aagent-ready).

## Docs

Both:

- [Status](safe-c-docs/status.md): what is usable today, why we need people to try it, checking without building, and which annotations other compilers also understand
- [Building](safe-c-docs/building.md): the release packages, Homebrew, building from source, and what each flag turns on
- Playground (C and C++): [safe-c-project.github.io](https://safe-c-project.github.io/)

Safe C:

- [Overview](safe-c-docs/overview.md): what the code looks like, results on real CVEs and NIST's Juliet suite, the standard
  library, how to adopt it, and the limits
- [Rules](safe-c-docs/rules.md) (every error, with its message), [annotations](safe-c-docs/annotations.md),
  [library types](safe-c-docs/types.md), [adoption](safe-c-docs/adoption.md), [examples](safe-c-docs/examples.md)
- [FFmpeg demo](safe-c-notes/demos/ffmpeg): a video thumbnailer against stock, unmodified FFmpeg, and six common FFmpeg
  mistakes it stops (five at compile time, one at run time)

Safe C++:

- [Safe C++ guide](safe-c-docs/safe-cxx.md): the model, what is refused and what to write instead, and how to report a hole
- Ports: [json11](clang/utils/safe-cxx/ports/json11), [argparse](clang/utils/safe-cxx/ports/argparse)

Apache License v2.0 with LLVM Exceptions, like LLVM.
