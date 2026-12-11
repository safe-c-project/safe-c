---
name: Memory safety bug
about: A program -fsafe-c or -fsafe-cxx accepts that has a memory error or a data race
labels: hole
---

**Program** (as small as you can make it):

```c
```

**Compiler:** the output of `safecc --version` (or `safec++ --version`) (or the commit), and the exact command you built with.

**Judge output** (`clang/utils/safe-c/holes/blind3/judge.sh` for memory, `clang/utils/safe-c/races/judge.sh` for races; for C++, `clang/utils/safe-cxx/holes/judge.sh` and `race-judge.sh`):

```
```

If you could not run a judge: the Safe C build's output and exit status, and the sanitizer report for the same program
built as plain C with `/usr/bin/clang -fsanitize=address,undefined -include safe-c-std/safec.h` (memory) or
`-fsanitize=thread` (races):

```
```

Out of scope: programs using `__unsafe`, `#pragma clang safe_c legacy`, edited `safe-c-types`
files, or inline assembly; false positives (file those as a normal issue); leaks and logic bugs; a run-time trap (that is Safe C working).
