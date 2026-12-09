---
name: Code that should compile
about: -fsafe-c or -fsafe-cxx refuses code you think is safe (a false positive or a missing library entry)
labels: request
---

**What we take** (see [safe-c-docs/trust-model.md, "Requests"](../../safe-c-docs/trust-model.md#requests)):

- **A bug:** a crash, a wrong or garbled error, or two spellings of the same code getting different verdicts.
- **A library entry:** a standard library function or type that returns or holds plain values, or borrows in a way the existing rules already check. Nothing new to trust, no new rule.
- **A standard safe primitive:** a `safe::` type that safe Rust and Circle's std2 also have (`guarded<T>` is `Mutex<T>`, `synchronized<T>` is `RwLock<T>`).

**What we decline, with a rewrite that compiles today:** anything else that needs new trusted code (a `safe::` wrapper with no Rust or Circle counterpart, new `__unsafe` library code), a new checker rule or exemption, or a looser rule (more statics, reader locks, output that aliases input). These are not bugs: the checker refuses what it cannot prove, and each new rule is where holes come from.

- [ ] This is a bug or a library entry as described above, not a new rule

**Program** (as small as you can make it; it should build with plain `g++`/`clang++`):

```cpp
```

**Error:**

```
```

**Compiler:** the output of `safecc --version` or `safec++ --version`, and the exact command.

**Why it is safe**, in a sentence or two:

**Passing controls** (nearby code that already compiles), if you have them:
