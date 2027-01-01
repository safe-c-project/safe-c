# Safe C++ and Circle's Safe C++ proposal

> **Prior work.** Sean Baxter and Christian Mazakas's [Safe C++ proposal (P3390)](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html),
> built in the [Circle](https://www.circle-lang.org/) compiler, showed that a borrow checker for C++ can work.
> `-fsafe-cxx` takes a different route: plain C++, stock libc++, no new syntax. Safe C, the C side, doesn't have a counterpart there.

The comparison lives in its own repository: **[safe-c-project/p3390-vs-fsafe-cxx](https://github.com/safe-c-project/p3390-vs-fsafe-cxx)**.
It maps each of Circle's additions to what `-fsafe-cxx` does instead, and runs every example from the proposal,
*Why Safety Profiles Failed* and the std2 test suite through both compilers, with both verdicts.
