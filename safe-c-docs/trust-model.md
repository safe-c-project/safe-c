# Trust model

Safe C++ follows Rust's split between checked code and trusted code.

| | Rust | Safe C++ |
|---|---|---|
| Checked | safe code | files compiled with `-fsafe-cxx` |
| Trusted | `unsafe` blocks, FFI, the standard library's internals | `__unsafe` functions, `class __unsafe`, the standard library, the `safe::` header, and library headers vouched for with `[[gsl::Owner]]`, `[[gsl::Pointer]]`, `[[clang::lifetimebound]]` or API notes |
| Contract | a function's signature and lifetimes | a declaration, its annotations, and the rules in [safe-cxx.md](safe-cxx.md) for reading them (what a returned reference or view borrows, what a non-const call ends, which raw pointers are refused) |

**What the checker guarantees.** Checked code that calls only trusted code honoring its contract has no
memory error of the covered kinds. The checker enforces every contract at every call site, and refuses
checked code that does something unsafe directly (dereferencing a raw pointer it cannot follow, touching a
mutable global, a cast it cannot check).

**What a library author promises.** A trusted body does what its declaration says. A method that returns
a view tied to `this` must not return one into an argument; a `const` method must not move the elements
it handed out; a class annotated `[[gsl::Owner]]` must own what it returns. If the body breaks its
declaration, that is a bug in that library, the way an unsound `unsafe` block is a bug in a Rust crate,
and the checker cannot see it.

**Who audits what.**
- Checked code: the checker. Blind rounds attack it with only the trusted code we ship
  ([BLIND-BRIEF.md](../clang/utils/safe-cxx/holes/BLIND-BRIEF.md)); the judges refuse attacker-written
  trusted headers.
- Trusted code we ship (the standard library rules, `safe::`, the API notes): us, as library code. A
  contract it breaks is our bug.
- Trusted code you write or include: you, as with `unsafe` in Rust. Keep it small; `grep __unsafe` and
  the annotations above list all of it.

## Requests

The same rule determines what refused code we change the checker for, whoever asks: an outside report, our
own ports, or our own ideas.

**Yes, we fix it:**
- **A bug:** a crash, a wrong or garbled error, a memory error the checker accepts, or two spellings of
  the same code getting different verdicts (`memset((v), 0, n)` versus `memset(v, 0, n)`).
- **A library entry:** a standard library function or type that returns or holds plain values, or
  borrows in a way the existing rules already check (`std::filesystem::status`,
  `std::dynamic_pointer_cast`, `std::this_thread::get_id`). Nothing new to trust, no new rule. It
  lands with tests for the unsafe forms next to it, which must stay refused.
- **A standard safe primitive in `safe::`:** a type safe Rust and Circle's std2 also ship (`guarded<T>` is
  `Mutex<T>`, `synchronized<T>` is `RwLock<T>`), whose safety comes from its signatures alone, with no
  new checker rule. It is trusted code we own, so it gets misuse tests and a blind round.

**No, please rewrite:** anything else that needs new trusted code (a `safe::` wrapper with no Rust or
Circle counterpart, new `__unsafe` library code), a new checker rule or exemption, or a looser rule (more kinds of statics, raw reader locks,
output that aliases input, borrows the checker would have to infer). These are not bugs: the checker
refuses what it cannot prove, and each new rule is new attack surface, which is where blind rounds have
found holes. The reply shows a rewrite that compiles today. A port that hits such a refusal records it
as a limit of the rules, not as compiler work.
