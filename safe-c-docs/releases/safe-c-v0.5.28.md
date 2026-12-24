This release adds `_Pre`, a condition every caller must prove at compile time, `-fsafe-c-bounds=proven` for C++, and fixes for more than 40 kinds of unsafe code that compiled. Most came from attacking our own checker.

**May break your build**

- **`safecc -fsyntax-only` and `safec++ -fsyntax-only` need a bounds mode.** Nothing is built, so no run-time check exists either, and that was easy to miss. Add one:

  | Flag | An index that can't be proven | Use it if |
  |---|---|---|
  | `-fsafe-c-bounds=proven` | is an error | you build with another compiler |
  | `-fsafe-c-bounds=runtime` | is left to the run-time checks | you build with Safe C |

- **`p = realloc(p, n)` is an error (C).** If it fails, the old block is lost. Use a second pointer:

  ```c
  char *_Owned _Nullable q = realloc(p, 16);
  if (!q) { free(p); return -1; }
  ```

- **An annotation that has no effect is an error (C)**, such as `int _Owned f(void)`, or two bounds annotations on one function.
- **Indexing an array of unknown length (`extern int a[];`) is an error in `__unsafe` too (C).** That access always stopped the program. Taking its address still works.
- **A library function that no one reviewed for use from several threads is an error (C).** Declare it in a [types file](https://safe-c-project.github.io/docs/annotations/).
- **A class with virtual methods can't go to another thread unless it is `final` (C++).** The real object can hold a pointer that the type doesn't show.
- **In `__bounds_proven` C++ code**, indexing a `std::deque`, `top()` on a `std::stack` and `p->front()` are errors. They had a run-time check and were never proven.

**New**

- **`-fsafe-c-bounds=proven` works in C++.** Every function is proven, as if each were marked `__bounds_proven`. It did nothing before.
- **`for (int x : v)` over any standard container** compiles in `__bounds_proven` C++ code.
- **A guide to [bounds checking](https://safe-c-project.github.io/docs/bounds/)** for C and C++, with the source and assembly of each mode side by side.
- **A warning for `sizeof(p)` on a local pointer (C).** It is 24, not 8, because a local pointer also holds its bounds.
- **`text.h` has `str_float` and `str_float_prefix` (C).**
- **`_Pre(condition)` (C).** The compiler proves the condition at every call, so the function needs no check of its own:

  ```c
  int get(const int *__counted_by(n) a, int n, int i) _Pre(0 <= i && i < n) __bounds_proven
  {
    return a[i];   // one load, no run-time check
  }
  ```

  A caller that hasn't checked `i` is an error.
- **`-fno-strict-aliasing` (C).** With this flag, casts between pointers to numbers of different types, and unions of numbers, are accepted. The Linux kernel is built this way. Files built with and without the flag don't link together.
- **An `__unsafe { }` block accepts any pointer cast (C).** You vouch for the type. The compiler still follows how long the object lives, so use after free, double free and leaks stay errors.
- **Macros whose value is a pointer, `({ ...; p; })`, work in checked code (C).** The kernel's `container_of` is one. The result is followed like a local variable.
- **A warning when a function hides the virtual function it looks like it overrides (C++).** For example, `void show()` in a class whose base has `virtual void show() const`.

**Safer**

These compiled before and are now errors:

- In `__bounds_proven` C++ code, an unproven index in a constructor's initializer list, in a default argument or default member value, or written as `v.operator[](i)`.
- Using a C++ reference after a `switch` over an enum, a float comparison or a `[[noreturn]]` virtual call that the checker wrongly took as never reached.
- Changing one of two nested C++ containers while holding a reference into it.
- Passing an iterator from a different container (C++).
- Reading a `std::chrono` field, or a `std::atomic` in C++17, that was never given a value.
- Code next to an `__unsafe { }` block in the same macro: it was trusted as if it were inside the block (C).
- Two C files that disagree about a nested struct, an array or a count: a link error, also with `-dead_strip`.
- Compiler flags that weaken the checks, now one list for C and C++. It now includes sanitizer ignore lists, which removed the division check.
- An index that signed overflow can make negative, in `__bounds_proven` code. `for (int i = 0; i < n; i++)` with a `size_t n` is one: write `size_t i`.
- An index cast from a wider type without a check for negative values, in `__bounds_proven` code.
- Using a pointer in the same call that frees or replaces it: `take(p, drop(&p))`.
- Returning the address of a field of a `_View` parameter.
- Passing data guarded by a lock to a call that gives the lock back in a later argument.
- `_Until_next_call` on a function with a body. It's for library functions.
- Reading or writing the fields of `struct arena` directly.
- `setpwent`, `endpwent`, `setusershell`, `res_init` and similar calls, which change state that every thread shares. Call them from a small `__unsafe` function.
- In `__bounds_proven` code, an index that depends on something that may have changed since it was checked: `*p` after `p++`, a field after its struct is assigned, or `s->i + (s->i = 0)`.
- In `__bounds_proven` code, an index that relies on a `switch` covering every enum value (add a `default`), or on a value too big for its bit-field.
- `atomic_fetch_add` and similar calls on an `atomic_bool`. Use `atomic_exchange` or an `atomic_int`.
- Defining your own `strlen`, `memcpy`, `bzero` or another function the compiler calls itself. Without a C library, define it `__unsafe`.
- `arena_alloc` with a smaller alignment than the type needs. `ARENA_ALLOC` picks the right one.
- Passing an `int *` where a `float *` is expected, also with the warning turned off.
- Using a pointer that a call may have freed, when it was tested only on some paths.

This compiled before and now works:

- `int *p = __builtin_addressof(x)` (C). `p` was never set, so the program read a garbage pointer. Apple's `-fbounds-safety`, which this builds on, has the same bug.

These now stop the program with a clear message. Before, the optimizer could remove a later bounds check:

- A vector shift by the width or more, or a vector or complex integer divided by zero.

**Fixed (C)**

- `free(p)` after a failed `realloc(p, n)` compiles. Before, the correct version was refused and the one that leaks was accepted.
- `if ((p = malloc(n)) == NULL)` compiles.
- `c[i++].p++` moves `i` once. It moved it twice.
- Complex division links on macOS: the package now includes the compiler's runtime library.
- A null pointer passed as `f(*p)` stops at a check instead of crashing.
- Reading a flexible array through a pointer from a legacy header no longer crashes the compiler.
- `_Static` accepts tables of function pointers.
- `-Wunused-unsafe` no longer suggests removing an `__unsafe` that the ownership rules need.
- Two borrow errors now say which rewrite fixes them.
- A `_Private` struct can hold a `__counted_by` pointer.
- `__builtin_launder(p)`, and `n ?: p` with an integer `n`, no longer crash the compiler.

**Fixed (C++)**

- `size()` and `empty()` on `std::unordered_set`, `std::multimap` and `std::multiset`, `capacity()` on `std::string`, `count()` on `std::bitset`, and similar calls that only return a number compile again. 0.5.27 refused them.

**Known issues (C)**

- Two ways to get past the link check remain, because they need a check when the program starts. They are listed in [status](https://safe-c-project.github.io/docs/status/).
