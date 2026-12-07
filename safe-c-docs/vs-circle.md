# Safe C++ and Circle's Safe C++ proposal

> **Prior work.** Sean Baxter and Christian Mazakas's [Safe C++ proposal (P3390)](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html),
> built in the [Circle](https://www.circle-lang.org/) compiler, showed that a borrow checker for C++ can work and set the
> bar this project measures its C++ side against. `-fsafe-cxx` takes a different route: plain C++, stock libc++, no new
> syntax. This page compares the two; Safe C, the C side, has no counterpart there.

Sean Baxter's [Safe C++ proposal](https://safecpp.org/draft.html) ([P3390](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3390r0.html),
implemented in [Circle](https://www.circle-lang.org/)) makes C++ memory safe by adding to the language. `-fsafe-cxx`
aims at the same guarantee with no new syntax: plain C++, with attributes other compilers ignore, and every construct
the checker cannot prove safe rejected. This page maps each of his additions to what `-fsafe-cxx` does instead.

## Addition by addition

| Circle adds | What it is for | `-fsafe-cxx` instead |
|---|---|---|
| `#feature on safety` | opt a file in | the `-fsafe-cxx` flag, per file |
| `safe` function specifier | checked functions may call only checked code | the whole file is checked; code that is not is `__unsafe` (an attribute behind a macro) |
| `unsafe { }`, the `unsafe` type qualifier | escape hatches | `__unsafe` functions and blocks; other compilers see an empty macro |
| Borrows `T^` / `const T^`, exclusivity | Rust's "one mutable or many shared" | plain `T&` and `const T&`, plus three rules (below) |
| Lifetime parameters `/a`, `where a : b` | say what a result borrows | elision rules, inference from the body within a file, and `[[clang::lifetimebound]]`, `[[clang::lifetime_params]]`, `[[clang::lifetime]]`, `[[clang::lifetimes]]` |
| Relocation `rel` / `cpy` | a move that ends the object | `std::move` plus a use-after-move check on locals |
| Initialization analysis | no use of uninitialized or moved-from objects | the use-after-move check; every field has a default value |
| `choice` and `match` | tagged unions, exhaustive matching | `std::variant`, `std::optional`, `std::expected`: a wrong access stops at run time; an empty local `optional` is a compile error |
| `[T; dyn]` slices | bounds-carrying views | `std::span`, `std::string_view`, hardened libc++ |
| `cell`, `ref_cell` | mutate through a shared borrow | monitor classes and atomics; `mutable` is refused |
| `send` / `sync` | which types may cross threads | built-in rules on what a `std::jthread` is given |
| Drop check (`drop_only`, phantom data) | destructors must not touch dead borrows | view classes have no destructor; containers of borrows only through std types |
| std2 (`vector`, `box`, `arc`, `mutex<T>`, `string_view/(a)`) | a library whose APIs state lifetimes | `std::` behind an allowlist, with invalidation, range and overlap rules, and hardened libc++ |

## Why no language change is needed

Each addition does two jobs: it tells the checker something, and it lets you write more programs. Safety needs only
the first.

- Most of the information is already in C++: `const` says what cannot change, `unique_ptr` and the containers say what
  owns, references, views and iterators say what borrows, and `[[gsl::Pointer]]` and `[[clang::lifetimebound]]` say
  where a borrow comes from. Where C++ is silent, a conservative default fills in: any non-const call may invalidate,
  and an unannotated result borrows from all its arguments.
- Where the information is missing, the code is rejected instead of extended: raw pointers, `new`/`delete`, unions,
  `mutable`, mutable globals, pointer fields.

The proposal's central argument is that C++ cannot be checked because it does not uphold exclusivity of mutable
references. Exclusivity prevents three things, and `-fsafe-cxx` prevents each with a narrower rule:

| Exclusivity prevents | Example | `-fsafe-cxx` rule | Result |
|---|---|---|---|
| a borrow invalidated through an alias | `f(vec[0], vec)` where `f` calls `push_back` | an argument overlapping a mutable reference argument is rejected; a non-const call ends borrows into the object | rejected |
| data races | shared mutable state | threads get owned data, `shared_ptr<const T>`, atomics or monitor classes | rejected |
| overlapping memory operations | `std::copy(v, v + 4, v + 1)` | a range is one container's `begin()`/`end()`; no pointer arithmetic | rejected |

Two mutable references to the same whole object are allowed: neither can dangle while the object lives.

## Every example, run

Every code example in the proposal, in Baxter's *Why Safety Profiles Failed*, and in the std2 test suite is run under
`-fsafe-cxx`, with both verdicts:

| | Proposal | Profiles paper | std2 tests | Total |
|---|---|---|---|---|
| Compared verdict to verdict | 43 | 32 | 40 | 115 (66%) |
| No `-fsafe-cxx` form (closest C++ and its error shown) | 29 | 0 | 18 | 47 (27%) |
| Not a program | 6 | 1 | 4 | 11 (6%) |

Of the 115 compared, `-fsafe-cxx` accepts no memory error, and rejects 22 safe programs Circle accepts.

## What this costs

- **Expressiveness.** The 47 examples with no form are the honest measure: two independent lifetimes related by an
  outlives constraint, exhaustive `match`, `cell`/`ref_cell`, user-declared send/sync, and a mutex guard that lends out
  the data it protects. Each needs a workaround or a different design.
- **Evidence, not proof.** Circle's guarantee follows Rust's model. `-fsafe-cxx`'s rests on a simpler model plus bans,
  backed by Baxter's cases, blind rounds of adversarial programs judged by AddressSanitizer, and a Lean model of the
  core borrow rules.
- **Attributes.** Other compilers ignore them, so the code builds everywhere, but they do mean something to the
  checker.
