# Bounds checking

[Back to the README](../README.md)

**Rule:** Every access is either proven in bounds at compile time or checked at run time, as long as you build with Safe C.
If you build with another compiler, only the proven ones are safe.

| An access is | When | How | A wrong index |
|---|---|---|---|
| **Proven at compile time** | in a `__bounds_proven` function | the compiler proves it from your tests and annotations | doesn't compile |
| **Checked at run time** | by default, when you build with `safecc` or `safec++` | C: against the pointer's count, or the bounds a local [wide pointer](#say-what-a-pointer-points-to) holds. C++: by [hardened libc++](https://libcxx.llvm.org/Hardening.html) | stops the program before the access |
| **Neither** | when you only check with Safe C and build with another compiler | nothing checks it | reads or writes out of bounds, as in ordinary C and C++ |

To check with Safe C and build with another compiler, prove everything: `-fsafe-c-bounds=proven` in C, `__bounds_proven`
on each function in C++. In C++ you can also turn on your own library's hardening.

There are two separate questions:

1. **How does the compiler know the bounds?** In C you say so once, on the pointer. In C++ the container knows its size.
2. **Is it proven or checked?** Checked at run time, unless you ask for a proof at compile time.

The answers combine freely. An annotation never changes when the check happens, and choosing when never changes what an
annotation means.

| | Safe C | Safe C++ |
|---|---|---|
| Bounds come from | `__counted_by(n)` and the others below | `std::vector`, `std::span`, `std::array`, `std::string` and other containers |
| Checked when it runs | the default | the default |
| Proven at compile time, one function | `__bounds_proven` | `__bounds_proven` |
| Proven at compile time, every function | `-fsafe-c-bounds=proven` | not available: the flag does nothing in C++ |
| Never checked | `__unsafe _No_bounds_checks` | a raw pointer in `__unsafe` code |
| Checks come from | Apple's [`-fbounds-safety`](https://clang.llvm.org/docs/BoundsSafety/BoundsSafety.html) | [hardened libc++](https://libcxx.llvm.org/Hardening.html) |

[Safe C](#safe-c) · [Safe C++](#safe-c-1) · [Which one to use](#which-one-to-use) · [Cost](#cost)

## Safe C

### Say what a pointer points to

| It points to | Write | You can |
|---|---|---|
| one object | nothing | `*p`, `p->x`. `p[1]` and `p++` are errors |
| `n` elements | `__counted_by(n)` | `p[i]` for `0 <= i < n` |
| `n` bytes | `__sized_by(n)` | the same, counted in bytes. For `void *` |
| everything up to `end` | `__ended_by(end)` | `p[i]` below `end` |
| a string | nothing on `const char *`, `__null_terminated` on `char *` | `*s`, `s++`. For `s[i]`, use `__null_terminated_to_indexable(s)` |

`n` is another parameter, another field of the same struct, or a constant.

**It may be null:** add `_Nullable`. The pointer is then null, or has `n` elements, and you must test it before use.
`__counted_by_or_null(n)` and `__sized_by_or_null(n)` mean the same thing in one word.

**Elements or bytes** is the only difference between `__counted_by` and `__sized_by`. Use `__counted_by` unless the
type is `void *`. To read bytes one at a time, take `const unsigned char *__counted_by(n)`: a `void *` can be passed on
or copied with `memcpy`, but not turned into another pointer type.

**Local variables don't need an annotation.** A local pointer takes its bounds from what you assign to it, and holds them:

**Example (safe):** `p` holds the bounds of `a`. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TcpNCsIwEIDRfU7xgZtWrOjW-nOQIiEmIwbKtDSThYp3F3cuH7xV1jjWJByLpST37ePsshpjKNbESYvx49r7OFU1Sf72bLQlbCj5Jd7QlreDvztzIvQOFrG6KMqFeVA69lcO7Hr3cV8)

```c
#include <stddef.h>
int last(const int *__counted_by(n) a, size_t n) {
  const int *p = a;
  return n ? p[n - 1] : 0;
}
```

**So a local pointer is a [wide pointer](https://clang.llvm.org/docs/BoundsSafety/BoundsSafety.html#internal-bounds-annotations)
(also called a fat pointer): 24 bytes instead of 8.** It is three addresses: the pointer, and where its block starts and
ends. This comes from Apple's `-fbounds-safety`.

- **Only locals are wide.** Parameters, results, struct fields and globals are 8 bytes, so struct layouts and calls are the
  same as in C, and Safe C code links with ordinary C libraries.
- **`sizeof(p)` of a local pointer is 24**, and the compiler warns about it. Write `sizeof(int *)` for the size of a stored
  pointer. `sizeof(*p)` is the size of an `int`, as always.
- **It is not an extra allocation.** The bounds sit in registers or on the stack, and the optimizer removes the ones
  that aren't used.
- **Other compilers use a plain 8-byte pointer.** If you only check with Safe C and ship with GCC or your usual Clang,
  nothing is wide in your program, and nothing checks bounds when it runs. Use `-fsafe-c-bounds=proven`.
- **To keep a local at 8 bytes**, declare it `int *__single p`. It can then point to one object only.

Error messages name these kinds. You rarely write them. LLVM's docs define
[each one](https://clang.llvm.org/docs/BoundsSafety/BoundsSafety.html#bounds-annotations):

| In a message | Means | Size |
|---|---|---|
| `__single` | one object: what an unannotated parameter or field is | 8 |
| `__bidi_indexable` | holds its bounds: what an unannotated local is | 24 |
| `__indexable` | holds its upper bound only | 16 |
| `__unsafe_indexable` | has no bounds, and is not checked | 8 |

### Choose when it is checked

| Mode | One function | Every function | An index that can't be proven |
|---|---|---|---|
| **Run time** (default) | `__bounds_unproven` | `-fsafe-c-bounds=runtime` | is checked, and stops the program if it is wrong |
| **Compile time** | `__bounds_proven` | `-fsafe-c-bounds=proven` | is an error that shows the check to write |
| **Never** | `__unsafe _No_bounds_checks` | there is no flag | is not checked |

An annotation on a function wins over the flag. Two of these annotations on one function are an error.

- **Mistakes that are certain are errors in both checked modes.** Passing an array of 4 with a count of 5 never compiles.
- **`__unsafe` alone does not turn bounds checks off.** Only `_No_bounds_checks` does, or an `__unsafe_indexable`
  pointer. In the compile-time mode, an index in `__unsafe` that can't be proven gets a run-time check.
- **`-O2` and `NDEBUG` keep the checks.** The optimizer removes only those it can prove.
- **`-fsyntax-only` checks what is decided at compile time,** so only the compile-time mode covers every index. Use
  `-fsafe-c-bounds=proven` if you check with `safecc` and ship with another compiler.

### Both together

| Access | Run time | Compile time |
|---|---|---|
| one object, `*p` | no check needed | no check needed |
| `__counted_by(n)`, `__sized_by(n)` | checked | proven from `if (i < n)` |
| an array, or an array field | checked | proven |
| a local copy of one of these, `q[i]` | checked | proven |
| a string, `*s` and `s++` | no bounds check: it stops at the 0 | the same |
| a string made indexable | checked | **can't be proven** |
| `__ended_by(end)` | checked | **can't be proven**: use a count |
| `*q++` through a count | checked | **can't be proven**: use `q[i]` |
| memory from `malloc`, in the same function | checked | **can't be proven**: pass it to a function that takes `__counted_by(n)` |
| a call `f(p, m)` | checked in the caller | proven from `if (m <= n)` |

### Where the test goes when you prove it

The compiler needs to see the test.

**Example (unsafe):** nothing says that `i` is below `n`. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.PcdBCsJADAXQfU7xwU0r0gsoXkQktJOogZKRmYyg0ruXbrp772Ce5iaKSw0RfQyvKzFPublUfpf8USfzwFOjS9lrYNuROeXmocLTt_Me4wnVfsoB32U9_gQUjVYc483uZ1poBQ)

```c
#include <stddef.h>
__bounds_proven
int get(const int *__counted_by(n) a, size_t n, size_t i) {
  return a[i];
}
```

```text
example.c:4:10: error: Safe C cannot prove 'i < n' for 'a[i]' ('a' holds 'n' elements) [SC0031]
```

**Example (safe):** the function tests it. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.PcdBCsJADAXQ_Zzig5tWinVf7UVEQjuT2mBJpJMRVLy7uNDdexvRuJTEOGRPiafd3Aei0YqmTLfV7qxB1HFhr6Jpdny3JYpW1DnR-Ki0xtAgy5PJoX9JjVcAZEIl6I_QGit7WRX7LuDn4STnDmhbmDIWG1IDNcSZ4zW8wwc)

```c
#include <stddef.h>
__bounds_proven
int get(const int *__counted_by(n) a, size_t n, size_t i) {
  if (i >= n) return 0;
  return a[i];  // one load, no check
}
```

**Example (safe):** its callers must, with `_Pre`. A caller that hasn't tested `i` doesn't compile. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.JcjBCsIwEEXRfb7irUoihbq3_oN7kSFNBgzKG0mTgoj_Lurqcq7IYp15lUe1TekKG2Lzybg2fLETSdbZNMvy9AyI4-_znxIgp6p-j_mIgmFAwQwGvBxQtfVKxHO5HIBpglFxt5hH0JCumm7u7T4)

```c
__bounds_proven
int at(const int *__counted_by(n) a, int n, int i) _Pre(0 <= i && i < n) {
  return a[i];  // one load, no check
}
```

`_Pre` also works in a run-time function: callers are still checked at compile time.

## Safe C++

There is nothing to annotate. Use a type that knows its size:

| Access | Result |
|---|---|
| `v[i]` on `std::vector`, `std::array`, `std::span`, `std::string`, `std::string_view`, `std::deque` | checked |
| `v.front()`, `v.back()`, `span.subspan(...)` | checked |
| an iterator moved past the end and read | checked |
| `for (int x : v)` | always in bounds |
| `v.at(i)` | throws `std::out_of_range`, as in any C++ |
| `p[i]` or `p + 1` on a raw pointer | error: take a `std::span` |
| `a[i]` on a C array | error: use `std::array` |
| `p[i]` on a `std::unique_ptr<T[]>` | error: it doesn't know its length. Use `std::vector` |

`-O2` and `NDEBUG` keep the checks, and the hardening mode of libc++ can't be turned down.

To prove a function's accesses when it compiles, annotate it with `__bounds_proven`.

**Example (unsafe):** nothing says that `v` has an element `i`. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.JcrBCYAwDAXQe6b4IIiCE6i4iEjBNkhAUmnTHhR39-D18RpRf5bAmCt7i2kh5_ZYNGR3pVhZSdRwsHU-ajZkC-P411nUFrR1-DHLzc4gPR4CEltJirrKNtFLHw)

```cpp
#include <vector>
__bounds_proven
int get(const std::vector<int> &v, std::size_t i) {
  return v[i];
}
```

```text
example.cpp:4:10: error: Safe C++ cannot prove 'i < v.size()' for 'v[i]' [SCX0228]
```

**Example (safe):** the test comes first, and the optimizer then removes the check. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.NYrBCgIxDAXv-YoHgrQg4nl37Y_IUrCNEpBU2rQHxX8XWbwNM7MTTY-eGcvgZKUGivFauuYWn7UMVhI13NlcKtoMzfI0besiagH7cdhkkxdHg3i8CZAbnCCcMY6_4LxHZetVcZoJfx4XWWf60Bc)

```cpp
#include <vector>
__bounds_proven
int get(const std::vector<int> &v, std::size_t i) {
  if (i >= v.size()) return 0;
  return v[i];
}
```

The proof covers `operator[]`, `front`, `back` and `subspan` on `std::vector`, `std::array`, `std::span`, `std::string`
and `std::string_view`. A `for (int x : v)` loop over any standard container is
always in bounds. An iterator moved by hand can't be proven, and neither can `d[i]` or `front()` on another container,
such as `std::deque`: both are errors.

In a `std::vector` loop, libc++ keeps one check per element that can never fail. To be rid of it in a hot loop, loop over
`std::span(v)` or use an index.

## Which one to use

1. Start with the default. In C, annotate parameters and fields until it compiles.
2. Measure. If a hot function is slow, annotate it with `__bounds_proven` and add the tests it asks for.
3. If one index can't be proven, move it to a small function without the annotation.
4. Turn a check off last (`__unsafe _No_bounds_checks` in C), with a comment that says why every access is in bounds.

If you only check with Safe C and ship with another compiler, there are no run-time checks. Then the compile-time mode
is the only one that covers every index.

## Cost

| | Overhead |
|---|---|
| Proven accesses | none |
| Safe C, run time | 0% to 49% in our ports, up to 72% on one ([numbers](guide.md#performance)) |
| Safe C++, run time | 0.30% on average at Google, 3% in our json11 port |

## When a check fails

Safe C prints the function and the expression, then stops. Build with `-g` for the line:

```text
panicked in 'f' (build with -g for the line): Bounds check failed: indexing above upper bound in 'p[i]'
```

Safe C++ stops without a message. A debugger shows the line.
