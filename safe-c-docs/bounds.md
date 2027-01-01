# Bounds checking

[Back to the README](../README.md)

**Rule:** Every access is either proven in bounds at compile time or checked at run time, as long as you build with Safe C.

From safest to least safe:

| | How | A wrong index |
|---|---|---|
| **1. Proven at compile time** | `-fsafe-c-bounds=proven` for every function, or `__bounds_proven` on one | **doesn't compile** |
| **2. Checked at run time** | the default when you build with `safecc` or `safec++` | **stops the program** before the access |
| **3. Neither** | you only check with Safe C, build with another compiler, and the access isn't proven | **undefined behavior**: it may crash, or silently read or overwrite other memory |

1. **Proven** is the safest, because a wrong index never ships. The compiler proves each access statically, from the
   function's own checks, such as `if (i < n)`, or from a contract that its callers must prove. In C, use a contract, `_Pre(0 <= i && i < n)`, where the
   callers already know that the index is good. It holds with any compiler you build with later.
2. **Checked** is the easiest, and still memory safe: a bug stops the program instead of corrupting memory. C checks
   against the pointer's count, or the bounds that a local [wide pointer](#say-what-a-pointer-points-to) holds. C++ uses
   [hardened libc++](https://libcxx.llvm.org/Hardening.html).
3. **Neither** is as unsafe as ordinary C and C++. If you can't build with `safecc` or `safec++`, use the first one. In
   C++ you can also turn on your own library's hardening.

**You can mix the first two.** Start with run-time checks everywhere, then prove the functions that matter most, one at a
time. Build with Safe C even if everything is proven: it also stops other mistakes at run time, such as dividing by
zero.

## The two steps

**Step 1: give the compiler the bounds.** You always need this, whichever way they are checked.

| | Where the bounds come from |
|---|---|
| Safe C | an annotation on the pointer, such as `__counted_by(n)` ([all of them](#say-what-a-pointer-points-to)). Without one, a parameter or field points to one object. Locals don't need one |
| Safe C++ | the container: `std::vector`, `std::span`, `std::array`, `std::string` and others know their size |

**Step 2: choose how each function is checked.** Every function uses exactly one of these.

| | Safe C | Safe C++ |
|---|---|---|
| **Checked at run time** | the default | the default |
| **Proven at compile time** | `__bounds_proven` on the function | `__bounds_proven` on the function |
| **Not checked** | `__unsafe _No_bounds_checks` on the function | not available for a whole function; a raw pointer in `__unsafe` code isn't checked |

`-fsafe-c-bounds=proven` changes the default to proven for every function, and `__bounds_unproven` puts one function back
to run-time checks. With `-fsyntax-only` you must pass this flag or `-fsafe-c-bounds=runtime`, because nothing is built
that could check an index later.

The steps don't affect each other: `__counted_by(n)` means the same in a proven function as in a checked one.

[How to tell which one you get](#how-to-tell-which-one-you-get) · [Safe C](#safe-c) · [Safe C++](#safe-c-1) · [Which one to use](#which-one-to-use) · [If you know Fil-C](#if-you-know-fil-c) · [Cost](#cost)

## How to tell which one you get

**In the source:** look for `__bounds_proven` on the function, or `-fsafe-c-bounds=proven` in the build. With either one,
every access in it is proven. Without them, assume that an access is checked at run time.

| In the source | An access in it is |
|---|---|
| `__bounds_proven` | statically proven by the function itself, for example by `if (i < n)` |
| `__bounds_proven` and a contract, `_Pre(...)` (C only) | statically proven at every call site, so the function doesn't have to check it |
| neither | checked at run time |

Below is the same function each way, built with `-O2`: source on the left, the ARM64 assembly it became on the right.
**A `*` is an instruction the compiler added to stop the program.** Labels are renamed to be readable.

### Checked at run time

Nothing says that `i` is below `n`, so the compiler adds the check. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.PY1BCsIwEEX3OcUHN62IPYDiRUSGNDPaQZlIMimoeHfbjbv3Fo-3UUuPxoJjdWa57qdTUHPcxLuUrTpW2xKl3MyFaXx11iPuUPUt5LA_aY9PAIp4K4Z41ssBGAZYBtG45FzpWfIsa5IRkSZJd2hFXM6MSYqEb_gB)

```c
int get(const int *__counted_by(n) a, │   get:
        size_t n, size_t i) {         │
  // not proven: check added          │
  return a[i];                        │ * cmp  x2, x1
                                      │ * b.ge panic
                                      │ * tbnz x2, #63, panic
                                      │   ldr  w0, [x0, x2, lsl #2]
}                                     │   ret
                                      │ * panic: bl safec_panic_at
```

### Proven, from a test in the function

The comparison is your own `if`. The access itself is one load. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.PY7RCsIwDEXf-xUXfNlEnO_qfkSkdGu2BiSVNhWm-O92IMtTAufcmx3L-CiecMnqPU3H0Btrh1jEZ_tM8UViWBQzaTNGyYr12ls7VkTJ22FppIU7IPObrEK2jVt8DMATGkZ_RcUSaUmC0xnoOiyxJCitmRkaCLUvTlX5Y-7G90puU5UcIVEDy7w6rn7sESiR-Zof)

```c
__bounds_proven                       │
int get(const int *__counted_by(n) a, │   get:
        size_t n, size_t i) {         │
  // your test is the proof           │
  if (i >= n) return 0;               │   cmp  x2, x1
                                      │   b.hs return_0
  // proven: no check                 │
  return a[i];                        │   ldr  w0, [x0, x2, lsl #2]
}                                     │   ret
```

### Proven, from a contract

`_Pre` moves the proof to the callers. A caller that can't prove it doesn't compile, so this function doesn't need a
test. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.JY3BCoMwEETv-Yo5iRbB3mv_ofdSQjSLLsimbFZBpP_e1F5mmMeD8X5Iq8Ts35o2EsdimMjqMUk2_NbF-7EoRtEPey0NQnty-Rc38A-l-or-DkZVlehRtMMBSraqIDz5dQO6DrSR7hjDspAiLEoh7jivI9ha5ARJNrNM4IwQY-EzKbmP-wI)

```c
__bounds_proven                       │
int get(const int *__counted_by(n) a, │   get:
        int n, int i)                 │
    _Pre(0 <= i && i < n) {           │
  // callers proved it: no check      │
  return a[i];                        │   ldr  w0, [x0, w2, sxtw #2]
}                                     │   ret
```

A caller that hasn't tested `i` gets this error:

```text
error: Safe C cannot prove '0 <= i', which 'get' requires of every caller [SC0031]
note: check it first, for example: if (0 > i) return -1;
```

### In C++

Checked at run time, by hardened libc++. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.JctBCsIwEAXQfU7xwU2lQve19CIiUicfM1hGSaalKN7diNsHb6cm8xKJoTwnG4Oa40Zvise-_9EgDyuO6iPWA_6uL16q7fEOQKYv2bCe9HwEug6zXqVtIYlyL_DEuiM3JGaGT_gC)

```cpp
int get(std::span<const int> v,   │   get:
        std::size_t i) {          │
  // not proven: libc++ checks it │
  return v[i];                    │ * cmp  x2, x1
                                  │ * b.hs trap
                                  │ * cbz  x0, trap
                                  │   ldr  w0, [x0, x2, lsl #2]
}                                 │   ret
                                  │ * trap: brk #0x1
```

Proven. The bounds check is gone. The one that remains is a null check, which `__bounds_proven` doesn't remove in C++.
[Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.XY5BCsIwEEX3OcUHNy2IdV1rLyIlaDq1wTIpySSg4t1NqCtn-eb9P7OzbJY4ErqwXrlXWt9c5DHo1btErCwL7iRVkLFti9IZx0GQeY-0x8bti3RmNd4KsBMqi_6MdCiLqq7hSaJnHE9A0-DpoodQaQmQmZBvuSknf1q62CGb_5OTwYEdtg9hZjKPUrHQJJjJk_qoLw)

```cpp
__bounds_proven                 │
int get(std::span<const int> v, │   get:
        std::size_t i) {        │
  // your test is the proof     │
  if (i >= v.size()) return 0;  │   cmp  x2, x1
                                │   b.hs return_0
  // proven: null check only    │
  return v[i];                  │ * cbz  x0, trap
                                │   ldr  w0, [x0, x2, lsl #2]
}                               │   ret
                                │ * trap: brk #0x5516
```

### Look at your own code

```bash
safecc -O2 -S -o - file.c | grep safec_panic_at      # C: each 'bl' line stops the program
safec++ -O2 -S -o - file.cpp | grep -E 'brk|ud2'     # C++: each line stops the program
```

The optimizer also removes run-time checks that your own tests make unnecessary. The first C example compiles to the same
code as the second if you add the `if`, even without `__bounds_proven`. The difference is that `__bounds_proven`
guarantees it: if a later edit breaks the proof, you get a compile error instead of a new check.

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
  pointer. `sizeof(*p)` is the size of an `int`, as always. A local declared `_Unchecked` is 24 bytes too.
  In checked code, using 24 where 8 was meant can't reach past a buffer: the access is refused or stops the program.
- **It is not an extra allocation.** The bounds sit in registers or on the stack, and the optimizer removes the ones
  that aren't used.
- **It may point outside its block, as long as you don't use it there.** `p + 100` on a block of 4 is undefined behavior
  in C. Here it is well defined: `p` keeps its bounds, and `p - 100` brings it back. Reading, writing or passing it on
  while it is outside stops the program. In a build with another compiler it is undefined behavior again.
- **Other compilers use a plain 8-byte pointer.** If you only check with Safe C and ship with GCC or your usual Clang,
  nothing is wide in your program, and nothing checks bounds when it runs. Use `-fsafe-c-bounds=proven`.
- **To keep a local at 8 bytes**, declare it `int *__single p`. It can then point to one object only.

Error messages name these kinds. You rarely write them. LLVM's docs define
[each one](https://clang.llvm.org/docs/BoundsSafety/BoundsSafety.html#bounds-annotations):

| In a message | Means | Size |
|---|---|---|
| `__single` | one object: what an unannotated parameter or field is | 8 |
| `__bidi_indexable` | holds its bounds: what an unannotated local is | 24 |
| `__indexable` | holds its upper bound only, so it can't move backward | 16 |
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
- **`-fsyntax-only` checks what is decided at compile time,** so only the compile-time mode covers every index. `safecc`
  and `safec++` ask you to choose: `-fsafe-c-bounds=proven` if you ship with another compiler, or
  `-fsafe-c-bounds=runtime` if you build with Safe C.

### Both together

| Access | Run time | Compile time |
|---|---|---|
| one object, `*p` | no check needed | no check needed |
| `__counted_by(n)`, `__sized_by(n)` | checked | statically proven by `if (i < n)` |
| an array, or an array field | checked | proven |
| a local copy of one of these, `q[i]` | checked | proven |
| a string, `*s` and `s++` | no bounds check: it stops at the 0 | the same |
| a string made indexable | checked | **can't be proven** |
| `__ended_by(end)` | checked | **can't be proven**: use a count |
| `*q++` through a count | checked | **can't be proven**: use `q[i]` |
| memory from `malloc`, in the same function | checked | **can't be proven**: pass it to a function that takes `__counted_by(n)` |
| a call `f(p, m)` | checked in the caller | statically proven by `if (m <= n)` |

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

**A result the callers can use:** `_Post` is the other direction. The function is checked to return only values the
condition holds for, and a caller uses the result as an index with no test of its own.

```c
static int clamp_index(int x, int n) _Pre(n > 0)
    _Post(0 <= _Result && _Result < n) {
  if (x < 0)
    return 0;
  if (x >= n)
    return n - 1;
  return x;
}

__bounds_proven int pick(int i) {
  int a[4] = {1, 2, 3, 4};
  return a[clamp_index(i, 4)];   // proven: the result is 0 to 3
}
```

A `return` that doesn't prove the condition is a compile error. `_Post` is for a function that returns an integer,
and a parameter it names can't be changed in the body, because callers read the condition with the value they passed.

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

`-O2` and `NDEBUG` keep the checks.

#### Which libc++ checks are on

[libc++ has four hardening modes](https://libcxx.llvm.org/Hardening.html): none, fast, extensive and debug. `safec++`
sets the fast mode and turns on bounded iterators for `span`, `string_view`, `string`, `vector`, `array` and
`optional`. You can't change the mode, up or down: defining `_LIBCPP_HARDENING_MODE` yourself is error SCX0225.

| libc++ check | What it checks | fast | extensive | In Safe C++ |
|---|---|---|---|---|
| valid-element-access | an index or iterator is inside the container | yes | yes | on |
| valid-input-range | a range given to the library is valid | yes | yes | on |
| non-null | a dereferenced pointer isn't null | | yes | a compile error instead ([SCX0216](errors.md#scx0216)) |
| non-overlapping-ranges | ranges passed together don't overlap | | yes | off |
| valid-deallocation | memory goes back to the allocator it came from | | yes | off |
| valid-external-api-call | an outside call, such as a pthread one, was used correctly | | yes | off |
| compatible-allocator | containers swapping nodes have compatible allocators | | yes | off |
| argument-within-domain | an argument is one the function accepts | | yes | off |
| pedantic | rules of the standard that are harmless in libc++ | | yes | off |
| semantic-requirement, internal | expensive checks and the library's own invariants | | | off (debug mode only) |

The fast mode is the one libc++ describes as the security-critical checks cheap enough for production. Hardened libc++
used alone doesn't check lifetimes: a use after free or a dangling iterator isn't in any of its modes. In Safe C++
those are compile errors.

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

## If you know Fil-C

Both check an index against a pointer's bounds. They differ in how they find those bounds, and in when they can check:

- **[Fil-C](https://fil-c.org/invisicaps) keeps the bounds with the object.** It looks them up when the program runs, and
  always checks then.
- **Safe C keeps them in the pointer's declared type.** `__counted_by(n)` tells the compiler that the count is in `n`. The
  value of `n` is usually only known when the program runs, so the index is checked then by default. In a
  `__bounds_proven` function it is proven at compile time instead.

| | Fil-C (InvisiCaps) | Safe C |
|---|---|---|
| Pointer in a local variable | address and `lower`; the upper bound is in the object's header | address, upper and lower bound: a [wide pointer](#say-what-a-pointer-points-to) |
| Pointer stored in memory | 8 bytes, with its `lower` in a separate aux allocation | 8 bytes, and **no bounds are stored for it** |
| Bounds of a pointer loaded from memory | read from the aux allocation | the field's type: `__counted_by(n)` reads `n` from the same struct, and no annotation means one object |
| When an index is checked | at run time | at run time by default, or proven at compile time |
| Object header | on every object | none: `malloc` returns ordinary memory |
| Integer turned into a pointer | allowed, and traps when used without a valid `lower` | compile error outside `__unsafe` |
| Use after free | stops the program | compile error |
| What you change | little or nothing: ordinary C is recompiled | the source: annotations, and code the checker can't follow |
| Linking with ordinary C libraries | they must be built with Fil-C | works, and their pointers and counts are trusted |

### Loading a pointer from memory

`v = b->data` is where the two differ most. Safe C reads two ordinary fields, and the type says that one is the count of
the other. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TY1LCsJAEET3c4oSN0lQcR_1CHoAkSbziQ6EDsz0RFS8u5NEwV1R1f3e0rPpknXYRbHWtZvbQUUJyQh0avFSQPRPRwKuc_YsqOh0Z2dBx9R1je4ciEyfWJwl_aA-EOeh4BK2kaZW71qNb1cnhek5Cv74lV79-L6cbPPJ5Bmwh14fZkp2tygWQ4ngJAXGduy-eTj7SxapDw)

```c
struct buf {
  size_t n;
  int *_Owned _Nullable __counted_by_or_null(n) data;  // 8 bytes in memory
};
```

```c
int get(const struct buf *b,      │   get:
        size_t i) {               │
  // address, from the field      │
  const int *v = b->data;         │ * cbz  x0, panic
                                  │   ldr  x8, [x0, #8]
  if (!v) return 0;               │   cbz  x8, return_0
  // bounds, from the count field │
  return v[i];                    │ * ldr  x9, [x0]
                                  │ * cmp  x1, x9
                                  │ * b.ge panic
                                  │ * tbnz x1, #63, panic
                                  │   ldr  w0, [x8, x1, lsl #2]
}                                 │   ret
                                  │ * panic: bl safec_panic_at
```

`v` is a wide pointer in the source, but the optimizer keeps only the parts it needs: one address and one count, each in a
register.

**Why the count can be trusted:** the compiler refuses code that changes `n` without `data`, or that stores a pointer to
fewer than `n` elements without a check. So the pair is correct whenever it is loaded:

```text
error: assignment to 'b->n' requires corresponding assignment to ... 'b->data'
```

**Common misconceptions:**

- **"Safe C pointers aren't tuples."** Local ones are, when the code needs their bounds. Stored ones aren't.
- **"Every pointer costs 24 bytes."** Only a local can, and an optimized build usually keeps less. Structs, arrays of
  pointers and calls use 8 bytes.
- **"Bounds must be stored with each pointer in memory."** The type holds them, so a pointer whose bounds the type can't
  describe is refused.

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
