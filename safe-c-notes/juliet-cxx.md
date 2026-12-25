# Juliet C++ gate

NIST Juliet C/C++ 1.3, the C++ cases only (every file of the case is `.cpp` or `.h`), against `-fsafe-cxx`. The C half
is in [juliet.md](juliet.md). Run 2026-12-25 with the frozen compiler `safe-c-linux-issues/build.snap`.

- `clang/utils/safe-cxx/juliet/port.ts`: rewrites one case into Safe C++ spellings
- `clang/utils/safe-cxx/juliet/juliet_port.hpp`: what the rewritten cases include
- `clang/utils/safe-cxx/juliet/score.ts`: ports, builds, runs and counts

```
export SDKROOT=$(xcrun --show-sdk-path) JULIET_ROOT=~/git/ref/juliet
CC=~/git/safe-c-linux-issues/build.snap/bin/clang++
S=clang/utils/safe-cxx/juliet/score.ts
bun $S --cc $CC --census --limit 40                                      # unported
bun $S --cc $CC --seconds 6900 --audit-port 20 --list-all --out full.json  # the result below
bun $S --plain --cwe 762,122,590,121,124,127,415,126,690,416,476 --limit 30 # gate audit
bun clang/utils/safe-cxx/juliet/port.ts <every file of one case>          # look at a port
```

## Scoring

A case is **strict** when its ported good version compiles under `-fsafe-cxx` and exits 0 on every input. Only then is
the bad version judged, ported by the same rules:

- **refused**: a compile error with an `[SCXnnnn]` code. An error without a code is counted apart as a type error and is
  not credited to the checker.
- **trap**: SIGTRAP or SIGILL raised inside the program (`juliet_trap.c` tells it from a trap inside macOS malloc), or
  libc++'s abort.
- **MISSED**: anything else, SIGSEGV included. It is then built with `/usr/bin/clang++ -fsanitize=address,undefined` and
  run. A report there is a confirmed false negative. A clean run means the ported bad version has no memory error left.

## Census, unported

40 cases per CWE (12 for CWE 843, which has no more). Every bad version and every good version is refused, in all 19
CWEs, 732 of 732 both ways. It says nothing about the bugs: `printLine` and the rest of Juliet's support library are
SCX0028 (not on the library list) in nearly every file, before `new` (SCX0048), `delete` (SCX0049) and raw indexing
(SCX0036) are counted.

## Result

All 14,944 C++ cases of the 19 CWEs, 5,563 s with 3 jobs.

| CWE | cases | run | ported | strict | refused | trap | type error | MISSED | of those, ASan report | good refused | good fails | other |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 762 | 3564 | 3564 | 3036 | 2886 | 2886 | 0 | 0 | 0 | 0 | 150 | 0 | 0 |
| 122 | 3418 | 3418 | 3030 | 2955 | 0 | 2925 | 0 | 30 | 0 | 75 | 0 | 0 |
| 590 | 2068 | 2068 | 1008 | 1008 | 1008 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 121 | 908 | 908 | 798 | 383 | 0 | 383 | 0 | 0 | 0 | 415 | 0 | 0 |
| 124 | 760 | 760 | 700 | 416 | 0 | 416 | 0 | 0 | 0 | 284 | 0 | 0 |
| 127 | 760 | 760 | 700 | 416 | 0 | 416 | 0 | 0 | 0 | 284 | 0 | 0 |
| 415 | 734 | 734 | 678 | 338 | 238 | 0 | 0 | 100 | 0 | 340 | 0 | 0 |
| 126 | 480 | 480 | 436 | 390 | 0 | 390 | 0 | 0 | 0 | 46 | 0 | 0 |
| 690 | 200 | 200 | 120 | 120 | 60 | 60 | 0 | 0 | 0 | 0 | 0 | 0 |
| 416 | 321 | 321 | 306 | 292 | 252 | 26 | 0 | 14 | 0 | 14 | 0 | 0 |
| 476 | 78 | 78 | 74 | 40 | 13 | 27 | 0 | 0 | 0 | 34 | 0 | 0 |
| all | 14944 | 14944 | 10886 | 9244 | 4457 | 4643 | 0 | 144 | 0 | 1642 | 0 | 0 |

CWE 401 (790 cases), 457 (388), 758 (216), 761 (120), 588 (46), 665 (41), 675 (40) and 843 (12) are not ported at all;
the reasons are below. Ported: 10,886 cases (73%). Strict: 9,244 (62%). Raw per-case data: `juliet-cxx-2026-12-25.json`.

No accepted bad version gave an ASan or UBSan report. The 144 MISSED cases ran clean there too, for these reasons:

| Cases | Which | Why nothing goes wrong |
|---|---|---|
| 100 | CWE 415, flow variants 33, 43, 62, 83, 84 | the second release goes through a reference, or in a destructor, and releases an empty owner |
| 14 | CWE 416, flow variants 43, 62 | the owner comes back empty and the required `if (!data) return;` stops the read |
| 30 | CWE 122 `sizeof_double`, `sizeof_int64_t`, `sizeof_struct` | `malloc(sizeof(data))` is 8 bytes on a 64-bit target, the size of the element, so Juliet's own bad version does not overflow; the port allocates one element either way |

### Does the port keep the bug?

Every 20th refused or trapped bad version (455 of them) was built with the plain compiler under ASan and UBSan. 434 gave a report. The 21
that ran clean: all 10 in CWE 415, 9 of 17 in CWE 416 (see below), and 2 in CWE 126 (`CWE129_fgets_84` and
`CWE129_rand_84`, which read index 100 or more of a 10-element stack array; probably too far past the end for ASan's redzone, not confirmed).

### Gate audit

`/usr/bin/clang++` in place of the checker, 30 cases of each ported CWE: 330 run, 275 ported, 263 strict, **263 MISSED**, nothing
refused or trapped. 221 of the 263 gave an ASan or UBSan report; 28 of the other 42 are CWE 415 and 12 are CWE 416.
Five ported CWE 124 good versions crash there: variants 43, 62 and 83, where the port's buffer dies with the function
that made it. Safe C++ refuses that code (SCX0215 and others), so they are not strict.

### Not ported, by reason

| Cases | Reason |
|---|---|
| 864 | free of a non-heap array: std::vector cannot take memory over (CWE 590) |
| 790 | leak: the ported owner frees on scope exit (CWE 401) |
| 438 | flow through a mutable global (CWE 122, 124, 126, 127, 415, 476, 590, 762) |
| 429 | uninitialized read: std::vector and std::array{} set every element (CWE 457, 665) |
| 246 | Windows only (CWE 121, 122, 124, 126, 127, 675, 761) |
| 233 | flow through void * (CWE 122, 124, 126, 127, 415, 416, 476, 590, 762) |
| 219 | flow through a union of pointers (CWE 122, 124, 126, 127, 415, 476, 590, 762) |
| 216 | uninitialized heap read: std::make_unique sets the value (CWE 758) |
| 148 | one virtual parameter takes both allocation kinds (CWE 762) |
| 122 | placement new into a smaller buffer (CWE 121, 122) |
| 80 | moves the owning pointer itself (data++) (CWE 761) |
| 74 | one struct field holds both allocation kinds (CWE 762) |
| 60 | NULL from malloc of an array: a std::vector is never null (CWE 690) |
| 58 | type confusion through void * (CWE 588, 843) |
| 30 | FILE * or file descriptor closed twice, not memory (CWE 675) |
| 20 | void * to wide or narrow string (CWE 121, 122) |
| 20 | FILE from fopen, NULL only if the open fails (CWE 690) |
| 11 | one-off case (CWE 416, 762) |

### Good versions refused

1,642 ported cases have a good version Safe C++ refuses. The largest groups: a release inside a loop, or a freed pointer
passed on to code that ignores it (CWE 415, 762 and 416, 426 cases, SCX0217); a `std::span` kept in a `std::list` or `std::map` (SCX0026); a second reference to a span
(SCX0004); a buffer Juliet leaks on purpose, returned from the function that made it (SCX0215); `extern std::atomic<int>` (SCX0024).

## What the porter does

| Juliet | Port |
|---|---|
| `T *p = new T` or `malloc(sizeof(T))`, later deleted or freed | `std::unique_ptr<T>`, `std::make_unique<T>()` |
| `new T[N]`, `malloc(N * sizeof(T))`, later deleted or freed | `std::vector<T>` of the same length |
| `delete p`, `delete [] p`, `free(p)` | `juliet::release(std::move(p))`, a by-value call that ends the owner |
| `T a[N]`, `alloca` | `std::array<T, N>` |
| `p = buffer`, `p = buffer - 8`, `p` never freed | `std::span<T>`, `.subspan(size_t(-8))` |
| `memcpy`, `strcpy`, `strncat`, `snprintf("%s")` and the wide forms | loops over the containers with the same lengths, no bounds tests of their own |
| CWE 590 and 762: memory given to the wrong release | `std::unique_ptr<T>(that pointer)`, which keeps the bug |
| CWE 690: a failed `malloc` | an allocator that always returns null |
| `badSink(p)` and the other flow variants | the owner is moved, the span is copied |

Except in CWE 476 and 690, the porter puts `if (!data) return;` before a dereference of a `unique_ptr` that came
from another function or branch, because Safe C++ requires that test. In CWE 476 and 690 null is the bug, so
nothing is added there.

## What the result does not show

- **CWE 415.** Moving an owner twice does nothing in plain C++, so the port of a double free has no memory error left to
  find. The refusals are the use-after-move rule. The double free itself needs `delete`, which Safe C++ refuses
  everywhere (SCX0049).
- **CWE 590 and 762.** The bug can be written only by handing a raw pointer to `std::unique_ptr`, and that is refused
  whatever the pointer is (SCX0030). These are real refusals of the bug, but one rule accounts for all of them.
- **CWE 416.** The port reads an owner after it was moved from, which is a null or empty owner, not freed memory. It does
  not test a borrow kept across a `delete`.
- The bounds CWEs (121, 122, 124, 126, 127) are where the port keeps the bug whole: the same index or length reaches a
  hardened container.
- The cases are small variations of a few templates. A clean result here does not mean the checker has no holes.

## Side findings, all false positives

- `if (d != nullptr) return *d;` on a `std::unique_ptr` that may be null is refused with SCX0216. `if (d)` and
  `if (d == nullptr) return 0;` are both accepted.
- `extern std::atomic<int> g;` is refused with SCX0024, whose note says to use `std::atomic<T>`. The definition
  `std::atomic<int> g{0};` is accepted. This refuses every flow variant 22.
- A template that passes its `std::span &` and `const std::array &` parameters to another template with the same
  parameters is refused with SCX0013, though calling the inner one directly is accepted.
