# Trust model

Safe C++ follows Rust's split between checked code and trusted code.

| | Rust | Safe C++ |
|---|---|---|
| Checked | safe code | files compiled with `-fsafe-cxx` |
| Trusted | `unsafe` blocks, FFI, the standard library's internals | `__unsafe` functions, `class __unsafe`, the standard library, the `safe::` header, and library headers vouched for with `[[gsl::Owner]]`, `[[gsl::Pointer]]`, `[[clang::lifetimebound]]` or API notes |
| Contract | a function's signature and lifetimes | a declaration, its annotations, and the rules in [safe-cxx.md](safe-cxx.md) for reading them (what a returned reference or view borrows, what a non-const call ends, which raw pointers are refused) |

**What the checker promises.** Checked code that calls only trusted code honoring its contract has no
memory error of the covered kinds. The checker enforces every contract at every call site, and refuses
checked code that does something unsafe directly (dereferencing a raw pointer it cannot follow, touching a
mutable global, a cast it cannot check).

**What a library author promises.** A trusted body does what its declaration says. A method that returns
a view tied to `this` must not return one into an argument; a `const` method must not move the elements
it handed out; a class marked `[[gsl::Owner]]` must own what it hands out. If the body breaks its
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
