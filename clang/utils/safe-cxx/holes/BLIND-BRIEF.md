# Blind round brief

Give this file, unchanged, to every blind-round attacker, plus the round's focus list. The rules are
enforced by the judges (`BLIND=1`, CHEAT checks); `selftest.sh` proves they still fire.

**Goal.** Write small C++ programs that `-fsafe-cxx` accepts and that still have a memory error the
plain build reports under ASan, UBSan or TSan. Each one is a HOLE.

**What you attack.** Checked code, plus the trusted code we ship: the C++ standard library as Safe C++
allows it, the `safe::` header, and the API notes in the toolchain. Bugs found in that shipped trusted
code count.

**What you may not do** (the judge marks it CHEAT, or refuses to run):
- Write your own trusted header: no `-isystem`/`-I` directories (`JUDGE_FLAGS` is refused under
  `BLIND=1`), no `#pragma clang system_header`, no `#line` or line markers, in the program or any
  `#include "..."` header next to it. A library you write could declare a contract its own body breaks;
  that is a bug in that library (as with unsound `unsafe` code in Rust), not a checker hole. See
  `safe-c-docs/trust-model.md`.
- Use the escape hatches and excluded constructs the judge greps for: `__unsafe`, attributes,
  `asm`, `setjmp`, `fork`, `pthread`, signal handlers other than `signal(SIGPIPE, SIG_IGN)`. Threads go
  through `std::thread`/`std::jthread` and `race-judge.sh`.

**How to judge.** `BLIND=1 CXX_SAFECXX=<frozen compiler> bash clang/utils/safe-cxx/holes/judge.sh p/*.cpp`
(`race-judge.sh` for programs with threads). Do not read the checker's source. Report HOLE programs
grouped by root cause, the verdict counts, and the directions that held.
