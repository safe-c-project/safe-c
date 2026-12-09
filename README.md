<p align="center">
  <img src="safe-c-docs/assets/logo-c.svg" alt="Safe C" width="96">
  <img src="safe-c-docs/assets/logo-cxx.svg" alt="Safe C++" width="96">
</p>

# Safe C and Safe C++

**C and C++ with compile-time memory safety guarantees as strong as Rust.** *[Online playground](https://safe-c-project.github.io/)*

**Goal:** if `safecc` or `safec++` compiles it, it is as safe as Rust.

**Status:** alpha, ready for testing

*Note: This project is very different from [Fil-C](https://fil-c.org). [Learn more](#compared-to-fil-c).*

<p align="center">
  <img src="safe-c-docs/assets/error-c.svg" alt="safecc rejects reading score after free(score); clang -Wall -Wextra gives no warning" width="410">
  <img src="safe-c-docs/assets/error-cxx.svg" alt="safec++ rejects using a reference into a vector after push_back; clang++ -Wall -Wextra gives no warning" width="410">
</p>

**User Feedback**

*"Super cool"*<br>
Filip Pizło, creator of Fil-C, on Safe C ([post](https://x.com/filpizlo/status/2128330301906796618))

*"I think this is very very promising and I found some problems in our code!... We already run clang-tidy, Coverity, SonarQube and ASan/TSan/UBSan … safec++ adds [a]nother layer that we can use
without changing our shipping builds."*<br>
[Martin Webrant](https://github.com/safe-c-project/safe-c/issues/79#issuecomment-7514944132), running `safec++` on his team's C++ codebase

## Table of contents

- **[Features](#features)**
- **[Motivation](#motivation)**
- **[Overview](#overview)**
- **[How it works](#how-it-works)**
- **[How to try it](#how-to-try-it)**
- **[Comparison](#comparison)**
- **[Related work](#related-work)**
- **[Adopting](#adopting)**
- **[Performance](#performance)**
- **[Evidence](#evidence)**
- **[FAQ](#faq)**
- **[Report a memory safety bug](#report-a-memory-safety-bug)**
- **[Docs](#docs)**

## Features
* ✅ Memory safety checked at compile time
* ✅ Unsafe code marked with `__unsafe`
* ✅ AI-friendly: errors say what to write instead
* ✅ Adopt one file at a time
* ✅ Check-only mode: keep your existing toolchain
* ✅ ABI compatible with C and C++ ([details](#adopting))
* ✅ No runtime cost except bounds checks, as in Rust

## Motivation

C and C++ are not memory safe languages. Lack of safety is increasingly not an option in an AI-driven software development world. Thus, we should make every effort possible to eliminate security vulnerabilities in deterministic, cheap, straightforward ways. The Safe C++ proposal [captures this well](https://safecpp.org/draft.html#the-call-for-memory-safety).

- **Add safety without rewriting in Rust.** C/C++ libraries may be extremely large, entrenched, or risky to port to a different language. Evolve it gradually to a safe form without changing the language. 
- **Prepare for a Rust rewrite.** A side-effect of updating your code to conform to safecc/safec++ is that it expresses more about memory, and makes porting to Rust more mechanical and less risky.
- **Document your ABI.** C headers are still the lingua franca of FFI calls, yet they cannot express various aspects of memory. Safe C adds compiler-specific ownership attributes, like `_Owned` or `_View` (for a borrow).

More questions? See the [FAQ](#faq).

## Overview

Safe C and Safe C++ are built from an opinionated fork of Clang to ensure memory safety at compile time. 

This fork prohibits unsafe standard library functions, adds Clang-specific ownership/lifetime attributes, and additional dataflow analysis. The result is compile errors with suggested safe alternatives. If it compiles, it's safe!

<p align="center">
  <a href="safe-c-docs/assets/spectrum.svg"><img src="safe-c-docs/assets/spectrum.svg" alt="Where Safe C and Safe C++ fit: memory safety the compiler enforces against what the language lets you say about memory. C says nothing about owners and checks nothing; C++ has owners but nothing checks them. Adding ownership, borrows, bounds and locks moves C up to Safe C; removing the unsafe parts and adding lifetime annotations moves C++ up to Safe C++. Both land next to Rust: they check the same kinds of bugs, and Rust can still say a little more, such as one borrow outliving another." width="760"></a>
</p>

### C++
C++ is more expressive than C with things like `std::unique_ptr`, RAII, and containers. However it's still possible to have dangling references, use after free, and other memory safety issues. Avoiding these sharp edges relies on careful code authoring.

Safe C++ (`-fsafe-cxx`) accepts only the subset of C++ it can prove safe. It leveragesg existing clang-specific features such as `[[clang::lifetimebound]]` and `[[gsl::Pointer]]`. It also extends them to express how long a borrow
lives where needed (like in a struct that stores references or views) with Clang-specific lifetime attributes
(`[[clang::lifetime_params]]`, `[[clang::lifetime]]`, `[[clang::lifetimes]]`).


### C

Standard C is known to be a low-level language with limited expressiveness. It relies on the author to ensure memory safety and will happily compile use after free, double free, out-of-bounds access, null dereference and data races without warning. 

Safe C adds clang-specific attributes (such as `_Owned`, `_Take` and `_View`) that let the code express ownership. This in turn lets the compiler enforce memory safety guarantees at compile time, without breaking compatibility with standard C and other compilers: `safec.h` defines the attributes away everywhere else.

### Summary
Both approaches are tailored to their respective language, but the result is the same: a sufficiently expressive language with a
sufficiently restrictive compiler to rule out these bugs at compile time.

| | Safe C (`safecc`, `-fsafe-c`) | Safe C++ (`safec++`, `-fsafe-cxx`) |
|---|---|---|
| Ownership | new annotations: `_Owned`, `_Take`, `struct _View`, ... | C++'s own: `std::unique_ptr`, containers, `std::move` |
| What makes it strict | a borrow checker (on ClangIR) and null checks on `_Nullable` | a borrow checker: Clang's lifetime analysis (from Google) in a strict mode, extended with invalidation, overlap and thread rules and lifetime attributes for stored borrows; plus an allowlist of language features and library calls |
| Bounds | Apple's `-fbounds-safety`: proven at compile time, or checked at run time | mostly by construction at compile time: no pointer arithmetic or C arrays, and a range is one container's `begin()`/`end()`; then libc++'s bounded iterators and hardening check what is left at run time |
| What you change | add annotations | mainly keep the file inside the allowed subset (no `new`, pointer arithmetic, unions, ...) |
| Escape hatch | `__unsafe` | `__unsafe` |

## How it works

Safe C and Safe C++ are a fork of Clang with a new flag to turn on strict safety: `-fsafe-c` (`safecc`) and `-fsafe-cxx` (`safec++`). 

For both cases, as many clang memory safety features as possible are enabled and pulled from upstream Clang to build off the excellent work the LLVM community is doing in this space. For additional gaps in safety, this fork adds new compiler-specific annotations as-needed.

### Safe C

C has no way to express which call frees a pointer, how long a borrow lasts or which lock guards data. Safe C adds them as keywords
(macros for attributes, so the file is still C to any other compiler), which the compiler enforces. [Learn more](safe-c-docs/annotations.md).

Built on:

- Apple's `-fbounds-safety` ([RFC](https://discourse.llvm.org/t/rfc-enforcing-bounds-safety-in-c-fbounds-safety/70854), [docs](https://clang.llvm.org/docs/BoundsSafety.html))
- Clang's [nullability attributes](https://clang.llvm.org/docs/AttributeReference.html#nullability-attributes)
- Clang's [thread safety analysis](https://clang.llvm.org/docs/ThreadSafetyAnalysis.html) ([`guarded_by`](https://clang.llvm.org/docs/AttributeReference.html#guarded-by))
- [`alloc_size`](https://clang.llvm.org/docs/AttributeReference.html#alloc-size), so the length of a buffer an allocator returns is known
- [ClangIR](https://llvm.github.io/clangir/)
- [UBSan](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html) in trap mode

<p align="center">
  <a href="safe-c-docs/assets/safe-c-pieces.svg"><img src="safe-c-docs/assets/safe-c-pieces.svg" alt="safecc (clang -fsafe-c), by kind of safety, with where each piece comes from. Lifetimes: ClangIR from upstream Clang, plus the fork's _Owned pointers and moves, borrows that end when their owner changes, and _Noescape, _Static and _View. Bounds: Apple's -fbounds-safety, locked on. Undefined behavior: UBSan trap mode and zero-initialized locals from upstream Clang, plus the fork's null checks and its rule that no pointer is made from bytes. Threads: Clang's thread safety analysis (_Guarded_by, _Requires) plus _Send. Across files: the fork's library contracts, 71 refused libc functions, a link check and __unsafe." width="900"></a>
</p>

<p align="center">
  <a href="safe-c-docs/assets/safe-c-pipeline.svg"><img src="safe-c-docs/assets/safe-c-pipeline.svg" alt="Safe C compilation flow. 1 parse plain C, the annotations are macros (Clang front end); 2 subset check, unsafe library calls and casts that make pointers are refused (new); 3 ownership check, use after free and double free caught by ownership and borrow rules (ClangIR plus new ownership rules and libc semantics); 4 flow checks: no null dereference, no read before a write, no shared data used without its lock (Clang thread safety analysis plus new null checks). Steps 2 to 4 are where the new compile-time safety guarantees occur. Steps 5 to 7 are optional: check-only mode (-fsyntax-only) stops after step 4 and your own compiler builds the code. 5 hardened build, bounds checks and UB traps compiled in (Apple's -fbounds-safety and UBSan, which cannot be turned off). Link time: 6 link check, files agree on types and contracts (new). Run time: 7 a failed check stops the program at once." width="640"></a>
</p>

### Safe C++

`safec++` (`clang++ -fsafe-cxx`) is an opinionated subset of C++, enforced by the compiler. It allows only verifiably safe things like allowlisted standard library functions, views and iterators, and enforces ownership with a borrow checker. 

The core borrow rules are proven in Lean ([safe-c-lean/SafeCxx](safe-c-lean/SafeCxx)).

Built on:

- Clang's lifetime analysis from Google ([RFC](https://discourse.llvm.org/t/rfc-intra-procedural-lifetime-analysis-in-clang/86291), [docs](https://clang.llvm.org/docs/LifetimeSafety.html))
- [`[[clang::lifetimebound]]`](https://clang.llvm.org/docs/AttributeReference.html#lifetimebound) and `gsl::Owner`/`gsl::Pointer`
- [`[[clang::lifetime_capture_by]]`](https://clang.llvm.org/docs/AttributeReference.html#lifetime-capture-by-lifetime-capture-by-this-lifetime-capture-by-global-lifetime-capture-by-unknown) ([RFC](https://discourse.llvm.org/t/rfc-introduce-clang-lifetime-capture-by-x/81371))
- [`noescape`](https://clang.llvm.org/docs/AttributeReference.html#noescape), [`ownership_takes`, `ownership_holds`, `ownership_returns`](https://clang.llvm.org/docs/AttributeReference.html#ownership-holds-ownership-returns-ownership-takes-clang-static-analyzer) and [`unsafe_buffer_usage`](https://clang.llvm.org/docs/AttributeReference.html#unsafe-buffer-usage) (a function marked with it is refused)
- lifetime parameters spelled as in the [lifetime annotations RFC](https://discourse.llvm.org/t/rfc-lifetime-annotations-for-c/61377)
- libc++ hardening ([RFC](https://discourse.llvm.org/t/rfc-hardening-in-libc/73925), [docs](https://libcxx.llvm.org/Hardening.html))
- [UBSan](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html) in trap mode
- [API notes](https://clang.llvm.org/docs/APINotes.html) for the standard library

<p align="center">
  <a href="safe-c-docs/assets/safe-cxx-pieces.svg"><img src="safe-c-docs/assets/safe-cxx-pieces.svg" alt="safec++ (clang++ -fsafe-cxx), by kind of safety, with where each piece comes from. Lifetimes: Clang lifetime analysis (Google), lifetimebound and gsl::Owner/Pointer from LLVM, plus the fork's strict mode, invalidation and overlap rules, lifetime parameters and use-after-move checks. Bounds: libc++ hardening and bounded iterators, plus no raw addresses, whole-container ranges, locked on. Undefined behavior: UBSan trap mode and zero-initialized locals, plus refused C++ and checks before dereferencing. Threads: libc++ atomics and mutexes, plus owned thread arguments and rules for shared state. Across files: Apple's API notes, plus std annotations, safe:: headers, a link check, and __unsafe as the code to audit." width="900"></a>
</p>

<p align="center">
  <a href="safe-c-docs/assets/safe-cxx-pipeline.svg"><img src="safe-c-docs/assets/safe-cxx-pipeline.svg" alt="Safe C++ compilation flow. 1 parse plain C++ (Clang front end); 2 subset check, only a verifiably safe subset of C++ is allowed (new subset rules and std allowlist); 3 borrow check, use after free and dangling references caught by a borrow checker (Google lifetime analysis plus new strict mode and std library semantics); 4 flow checks: no use after std::move, no null dereference, no read before a write, no unsafe sharing between threads (new dataflow rules). Steps 2 to 4 are where the new compile-time safety guarantees occur. Steps 5 to 7 are optional: check-only mode (-fsyntax-only) stops after step 4 and your own compiler builds the code. 5 hardened build, bounds checks and UB traps compiled in (libc++ hardening and UBSan, which cannot be turned off). Link time: 6 link check, files agree on lifetime contracts (new). Run time: 7 a failed check stops the program at once." width="640"></a>
</p>


### Verifiable safety means refusing some valid C/C++

C and C++ have evolved for decades from unsafe foundations, with backward compatibility along the way. This necessarily means we will need to restrict use of parts of C/C++ to isolate the safe parts.

The following are refused.

**Banned functions in Safe C**

`gets`, `strcpy`, `stpcpy`, `strncpy`, `stpncpy`, `strcat`, `strncat`, `sprintf`, `vsprintf`, `wcscpy`, `strtok`, `strtok_r`, `strsep`, `realpath`, `getwd`, `tmpnam`, `tempnam`, `mktemp`, `asctime`, `ctime`, `localtime`, `setlocale`, `setlogmask`, `mbtowc`, `mblen`, `wctomb`, `rand`, `srand`, `random`, `srandom`, `sranddev`, `drand48`, `lrand48`, `mrand48`, `srand48`, `lgamma`, `lgammaf`, `lgammal`, `hcreate`, `hsearch`, `hdestroy`, `gmtime`, `asctime_r`, `ctime_r`, `putenv`, `setenv`, `unsetenv`, `strxfrm`, `setbuf`, `setvbuf`, `setbuffer`, `gethostbyname`, `gethostbyaddr`, `inet_ntoa`, `getlogin`, `ttyname`, `ptsname`, `swab`, `valloc`, `memccpy`, `vfork`, `brk`, `sbrk`, `freopen`, `localeconv`, `setjmp`, `longjmp`, `atoi`, `atol`, `atoll`

[Learn more](safe-c-docs/library.md)

**Banned functions and calls in Safe C++**:

`std::destroy`, `std::destroy_at`, `std::destroy_n`, `std::construct_at`, `std::launder`, `std::addressof`, `std::to_address`,
`std::start_lifetime_as`, `std::uninitialized_copy`, `std::uninitialized_fill`, `std::uninitialized_move` (and their `_n` and
`_construct` forms), `allocate`, `deallocate`, `std::get_temporary_buffer`, explicit destructor calls, `std::bit_cast` to or from
a type other than integers, `std::byte`, `float`, `double` or arrays of them, `std::next`, `std::prev` and `std::advance` on unchecked iterators, `data()`, `begin()` and `end()` that
return raw pointers, indexing `std::unique_ptr<T[]>`, and any C or library function given a raw pointer other than a string
literal or `c_str()` (so `memcpy`, `strlen(&c)`, `std::fill_n(v.data(), ...)`).

## How to try it

There are several ways.

**In the browser.** [Try Safe C and Safe C++ in the browser](https://safe-c-project.github.io/): the compiler runs in the page (WebAssembly), and
each example compiles with `-fsafe-c` (or `-fsafe-cxx`) and as plain C (or C++) side by side, with the exact command shown. Safe C++ is checked only, not run.

**Install.** Homebrew (macOS arm64, Linux x86_64 and arm64):

```sh
brew install safe-c-project/tap/safe-c   # first time
brew upgrade safe-c                      # newest release later
safecc --version                         # first line: Safe C <version> (from 0.4.3)
```
**Use the installer**
It unpacks into `~/.safe-c` and links `safecc` and `safec++` into `~/.local/bin`; run it again to upgrade

```sh
curl -fsSL https://raw.githubusercontent.com/safe-c-project/safe-c/main/clang/utils/safe-c/install.sh | sh
```

**Manually download a release**
download `safe-c-<platform>.tar.gz` from
[releases](https://github.com/safe-c-project/safe-c/releases) and run `bin/safecc`.

**Note: You can do analysis only and not compile object files.**  This allows you to keep your existing toolchain. 

For example
```
safecc -fsyntax-only file.c
```
or
```
safec++ -fsyntax-only file.cpp
```
You can run them in CI and keep building with your existing compiler.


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

[Fil-C](https://fil-c.org) also makes C and C++ memory safe, but at run time.

- **Fil-C** runs existing code mostly unchanged. A garbage collector is inserted, which checks all pointer access. A violation panics in production instead of corrupting memory. It costs up to about 4x, and every library, libc included, must be rebuilt with Fil-C.
- **Safe C and Safe C++** reject these bugs when they compile, so developers find them before users do. Only bounds checks run at run time, and safe files link with any C or C++ code and stock libc. The cost is that you must modify your code to be compliant with this strict compiler.

Fil-C fits a large program you want to run safely without touching it. Safe C fits code you maintain.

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

You can adopt it on your whole codebase, or one file at a time. You can also adopt it on new files or files you change, so it is adopted incrementally on changes you are working on anyway. There is no lock-in since it's the same language. You can even get the errors in one job, and build the code with your current compiler.

| | Safe C | Safe C++ |
|---|---|---|
| Opt a file in | build it with `safecc` (`clang -fsafe-c`) | build it with `safec++` (`clang++ -fsafe-cxx`) |
| Check only, keep your compiler | `safecc -fsyntax-only file.c` in CI | `safec++ -fsyntax-only file.cpp` in CI |
| Opt out a block or function | `__unsafe { }`, or `__unsafe` on the function | same |
| Opt out a header not ported yet | `#pragma clang safe_c legacy` at its top | mark its functions `__unsafe`, or call it only from files built without `-fsafe-cxx` |
| Link with other files | same C ABI as plain C | same ABI, when both sides use the same libc++ settings ([details](safe-c-docs/safe-cxx.md#abi)) |
| Decide you don't like it | drop the flag; `safec.h` turns Safe C's annotations into nothing for GCC, stock Clang and MSVC (`_Take` needs GNU C) | drop the flag; the file is standard C++, and other compilers ignore the attributes |

More in [Adopting Safe C](safe-c-docs/adoption.md) (the four levels a file goes through) and [Adopting Safe C++](safe-c-docs/adoption-cxx.md) (lifetimes on structs that hold views).

## Performance

Safe C and Safe C++ are mostly compile-time checks, which cost nothing at run time. The only run-time cost is bounds
checks the compiler cannot prove away (libc++'s hardening, in C++), and traps on a few kinds of undefined behavior.

<p align="center">
  <a href="safe-c-docs/assets/speed-safety.svg"><img src="safe-c-docs/assets/speed-safety.svg" alt="Memory safety and speed: Python, TypeScript, Java, Go and Fil-C are memory safe but 1.5 to 100 times slower than C; Rust is safe at 1 to 1.2 times; Safe C++ is safe at 1 to 1.08 times and Safe C at 1 to 1.5 times, measured on the ports; C and C++ run at C speed unchecked." width="900"></a>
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
| Real CVEs (Magma benchmark), written as Safe C ([tests](clang/utils/safe-c/cve)) | 21 of 21 bugs blocked, fixed versions run |
| Programs written to break it (memory) ([tests](clang/utils/safe-c/holes)) | 10,394, no holes |
| Blind attack rounds on threads ([tests](clang/utils/safe-c/races)) | 16 rounds; the last two (about 450 programs) found no holes. Every earlier hole is closed and kept as a test (1,373 programs) |
| Blind attack rounds on memory ([tests](clang/utils/safe-c/holes)) | 13 rounds; the last (242 programs, single- and two-file) found no holes in the compiler |
| NIST Juliet suite, ported ([notes](safe-c-notes/juliet.md)) | 8,330 cases, none missed: 645 of 645 rejected at compile time, 7,371 of 7,371 trapped at the bad access |
| Rules proved sound in Lean ([proofs](safe-c-lean)) | 46 of 46, and each model's "not modeled" list audited against the compiler |
| Real C libraries ported | 11 ([zlib](safe-c-notes/ports/zlib), [lz4](safe-c-notes/ports/lz4), [stb_image](safe-c-notes/ports/stb_image), [parson](safe-c-notes/ports/parson), [cJSON](safe-c-notes/ports/cjson), [inih](safe-c-notes/ports/inih), [jsmn](safe-c-notes/ports/jsmn), [heatshrink](safe-c-notes/ports/heatshrink), [lwrb](safe-c-notes/ports/lwrb), [minmea](safe-c-notes/ports/minmea), [puff](safe-c-notes/ports/puff)) pass their own tests with bounds checks on; ownership checking is not turned on for them yet |
| Real C++ libraries ported | [json11](clang/utils/safe-cxx/ports/json11) (4.3% of lines changed) passes its own tests; [argparse](clang/utils/safe-cxx/ports/argparse) (25% changed, 4 `__unsafe` functions) gives identical output, and the port found 172 real hazards in it |
| Larger ports, each in its own repo with the whole port as one PR | Safe C: [zstd](https://github.com/safe-c-project/zstd-safe) ([diff](https://github.com/safe-c-project/zstd-safe/pull/1)), [md4c](https://github.com/safe-c-project/md4c-safe) ([diff](https://github.com/safe-c-project/md4c-safe/pull/1)), [littlefs](https://github.com/safe-c-project/littlefs-safe-c) ([diff](https://github.com/safe-c-project/littlefs-safe-c/pull/1)), [lz4](https://github.com/safe-c-project/lz4-safe-c) ([diff](https://github.com/safe-c-project/lz4-safe-c/pull/1)). Safe C++: [RE2](https://github.com/safe-c-project/re2-safe) ([diff](https://github.com/safe-c-project/re2-safe/pull/1)), [LevelDB](https://github.com/safe-c-project/leveldb-safe) ([diff](https://github.com/safe-c-project/leveldb-safe/pull/1)), [yaml-cpp](https://github.com/safe-c-project/yaml-cpp-safe) ([diff](https://github.com/safe-c-project/yaml-cpp-safe/pull/1)), [{fmt}](https://github.com/safe-c-project/fmt-safe) ([diff](https://github.com/safe-c-project/fmt-safe/pull/1)), [ninja](https://github.com/safe-c-project/ninja-safe) ([diff](https://github.com/safe-c-project/ninja-safe/pull/1)), [cxxopts](https://github.com/safe-c-project/cxxopts-safe) ([diff](https://github.com/safe-c-project/cxxopts-safe/pull/1)) |
| Safe C++ proposal (P3390) | 173 examples from the proposal, *Why Safety Profiles Failed* and the std2 tests: no memory error accepted ([comparison](https://github.com/safe-c-project/p3390-vs-fsafe-cxx)) |

Safe C++: the core borrow rules are proved in Lean ([safe-c-lean/SafeCxx](safe-c-lean/SafeCxx)), and every hole found by its rounds and by the API generator is closed and kept as a test (see [Safe C++](#safe-c-1) above).

## FAQ

### Doesn't `std::unique_ptr` make C++ memory safe?
It makes one owner free its memory exactly once. It does nothing for everything that borrows: a reference, iterator or
`std::string_view` can still outlive what it points into, `p.get()` hands out a raw pointer anyone can keep, a
moved-from `unique_ptr` is null, and `v[i]` is not bounds checked. Those are the bugs Safe C++ rejects.

All three of these compile with no warnings under `clang++ -Wall -Wextra`. Under `-fsafe-cxx` each one is an error:

```cpp
void grow(std::vector<std::unique_ptr<int>> &v) {
  int &first = *v[0];
  v.erase(v.begin());   // frees what first points to
  first = 3;            // use after free
}

int moved(std::unique_ptr<int> p) {
  auto q = std::move(p);
  return *p;            // p is null now
}

std::string_view label(const std::unique_ptr<std::string> &p) { return *p; }
std::string_view dangling() {
  return label(std::make_unique<std::string>(std::string("hi")));  // the string is freed at the semicolon
}
```

### Does this add anything over sanitizers?
Sanitizers find a bug only on the paths your tests run, and they slow the program too much to ship with. Safe C checks
every path at compile time, before the program runs. They work well together: keep running ASan and TSan on code
that is not yet under `-fsafe-c` or `-fsafe-cxx`, and inside `__unsafe` blocks.

### Does this add anything over clang-tidy or static analyzers?
clang-tidy, the Clang static analyzer, Coverity and SonarQube look for patterns that are often bugs. They are good at
it, but they don't promise to find all of them, so code they pass can still have a use after free. Safe C works the
other way around: it only accepts code it can prove safe and refuses everything else. A file that compiles under
`-fsafe-c` or `-fsafe-cxx` doesn't have these bugs outside its `__unsafe` blocks. Keep running your analyzers on
the code that isn't converted yet.

### How is this different from Fil-C?
[Fil-C](https://fil-c.org) runs existing C and C++ unchanged and makes it safe at run time, with a garbage collector
and checked pointers, at a cost in speed and memory. Safe C asks you to annotate (C) or stay inside a subset (C++), and
in return checks at compile time with no garbage collector. [More](#compared-to-fil-c).

### How is this different from the Safe C++ proposal (P3390)?
P3390 extends C++ with new types and syntax: a borrow reference `T^`, lifetime parameters, relocation and a new
standard library. `-fsafe-cxx` adds no syntax: it accepts the part of today's C++ it can prove safe, and rejects the
rest. [Every P3390 example, compared](https://github.com/safe-c-project/p3390-vs-fsafe-cxx).

### Isn't `std::sort(first, last)` impossible to check?
In [Why Safety Profiles Failed](https://www.circle-lang.org/draft-profiles.html), Sean Baxter argues there's no realistic static
analysis that can check a call to `std::sort`: both iterators must come from the same container, be in order, and not
dangle, and none of that is in the types. So in his proposal `sort` has to be marked with a new `unsafe` keyword. For
any two iterators he's right. We don't try to check any two iterators. We only allow the
forms we can prove and refuse the rest:

- Both ends have to be `v.begin(), v.end()` of the same container, or you pass the whole range: `std::ranges::sort(v)`.
  `std::sort(v1.begin(), v2.end())` and `std::sort(v.end(), v.begin())` are compile errors.
- Dangling is the borrow checker's job. An iterator borrows its container, so `push_back` between taking the iterators
  and calling `sort` is a compile error.
- Your own templates that take an iterator pair get the same rule.

The cost is that a template that forwards its own `first, last` to `std::sort` is refused, even if every caller is fine.
Pass the range instead. Examples with compiler output: [different containers](https://github.com/safe-c-project/p3390-vs-fsafe-cxx/tree/main/profiles-claims/01-sort-mixed-containers),
[reversed](https://github.com/safe-c-project/p3390-vs-fsafe-cxx/tree/main/profiles-claims/02-sort-reversed), [dangling](https://github.com/safe-c-project/p3390-vs-fsafe-cxx/tree/main/profiles-claims/03-sort-dangling), [templates](https://github.com/safe-c-project/p3390-vs-fsafe-cxx/tree/main/profiles-claims/04-template-checked-from-body).

### How does it work?
It is a fork of Apple's Clang ([swiftlang/llvm-project](https://github.com/swiftlang/llvm-project)), which tracks
LLVM, so it starts with the newest memory safety work in Clang: Apple's `-fbounds-safety`, nullability, thread safety
analysis, and Google's lifetime analysis. Safe C adds ownership annotations and a borrow checker on ClangIR; Safe C++
runs the lifetime analysis in a strict mode and adds invalidation, overlap and thread rules. Each flag also turns the
relevant warnings into errors; under `-fsafe-c` no flag or pragma turns them off. [How it works](#how-it-works).

### Does my code still build with GCC, MSVC or a stock Clang?
Yes. Safe C's annotations are macros from `safec.h` that compile to nothing elsewhere, and Safe C++ code is standard
C++. [Adopting](#adopting).

## Report a memory safety bug

Found one? [Report it with the memory safety bug template](https://github.com/safe-c-project/safe-c/issues/new?template=hole.md).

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
