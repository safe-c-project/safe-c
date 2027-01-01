# Memory safety rules

The compiler ensures memory safety by enforcing these 11 rules. Any time a memory safety issue is found, it traces to one of
them. The core rules are also [proven sound in Lean](#proof).

If you find that one of these rules is violated in practice, that's a bug in our implementation. Please
[file an issue](https://github.com/safe-c-project/safe-c/issues) so we can fix it.

<!-- generated:safety-rules -->
**Safe C++**

1. [Every memory access shall be strongly typed](#cxx-1) · [errors](errors.md#rule-1)
2. [A function shall have exclusive access to any data it changes](#cxx-2) · [errors](errors.md#rule-2)
3. [An object shall not be freed, moved or reallocated while a borrow of it is in use](#cxx-3) · [errors](errors.md#rule-3)
4. [A borrow shall not outlive the object it points to](#cxx-4) · [errors](errors.md#rule-4)
5. [Every access shall be in bounds](#cxx-5) · [errors](errors.md#rule-5)
6. [Memory shall be set before it is read](#cxx-6) · [errors](errors.md#rule-6)
7. [Threads shall share mutable data only through locks or atomics](#cxx-7) · [errors](errors.md#rule-7)
8. [Every allocation shall have one owner, which frees it exactly once](#cxx-8) · [errors](errors.md#rule-8)
9. [Checked code shall not break an invariant that unsafe or library code relies on](#cxx-9) · [errors](errors.md#rule-9)
10. [A pointer that may be null shall be checked before it is used](#cxx-10) · [errors](errors.md#rule-10)
11. [Undefined behavior shall not occur](#cxx-11) · [errors](errors.md#rule-11)

**Safe C**

1. [Every memory access shall be strongly typed](#c-1) · [errors](errors-c.md#rule-1)
2. [A function shall have exclusive access to any data it changes](#c-2) · [errors](errors-c.md#rule-2)
3. [An object shall not be freed, moved or reallocated while a borrow of it is in use](#c-3) · [errors](errors-c.md#rule-3)
4. [A borrow shall not outlive the object it points to](#c-4) · [errors](errors-c.md#rule-4)
5. [Every access shall be in bounds](#c-5) · [errors](errors-c.md#rule-5)
6. [Memory shall be set before it is read](#c-6) · [errors](errors-c.md#rule-6)
7. [Threads shall share mutable data only through locks or atomics](#c-7) · [errors](errors-c.md#rule-7)
8. [Every allocation shall have one owner, which frees it exactly once](#c-8) · [errors](errors-c.md#rule-8)
9. [Checked code shall not break an invariant that unsafe or library code relies on](#c-9) · [errors](errors-c.md#rule-9)
10. [A pointer that may be null shall be checked before it is used](#c-10) · [errors](errors-c.md#rule-10)
11. [Undefined behavior shall not occur](#c-11) · [errors](errors-c.md#rule-11)
<!-- end generated:safety-rules -->

<a id="cxx"></a>

## Safe C++

<a id="cxx-1"></a>

### 1. Every memory access shall be strongly typed

**Rule:** Memory is read only as the type it holds, so a cast that reads it as another type is refused.

**Example (unsafe):** an `int` read as a `float` through a cast. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.LYwxCoAwFEP3niKTtF10V7yKfLVCQav8fqEg3t1W3ZK8JMu6k2D0ErUPgmRwKaCuwY7mCAooMWWFpVQzZCcnB1h2GTk-sh8mitK9BdheV8m06laqTDfyQX-v_7Ap7AE)

```cpp
float bits(int x) {
  // reads an int as a float
  return *reinterpret_cast<float *>(&x);
}
```

```text
example.cpp:3:11: error: reinterpret_cast is not allowed; it reads memory as a type it does not hold, which can forge a pointer [SCX0050]
```

**Example (safe):** the bits are copied into a new `float`. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.LYxBCoMwEEX3c4oP3cSVXVvxKhLjSAfspJgRBendG6O7D--_9xAN8zoy2kGso2mO3pBncqKGvcJBQF0jxK9wgr25UGQa4aG8oTj5tbCtiyLZ2DT50wefrC2wc3v1oh_R2fx4UXd1b-N5sj8)

```cpp
#include <bit>
float bits(int x) {
  // copies the bits into a new float
  return std::bit_cast<float>(x);
}
```

<a id="cxx-2"></a>

### 2. A function shall have exclusive access to any data it changes

**Rule:** Two arguments can't refer to overlapping memory if the function can write through either. Inside a function,
two names for the same memory are safe because of rule 3: a use of one name after the other invalidates it is refused.

Two names for the same memory, where at least one can write, is commonly called *mutable aliasing*.

**Example (unsafe): two arguments alias.** `out` and `in` are the same string, so `push_back` may move the buffer the loop is reading: a use after free. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.VY7NDoJADITv-xQTTMyaEPGMP69ClgVho3TJtmtijO9ulQve2pl-M90E8vfc9TixpEDDxZhHDB18nJ9NIImWpavrxcQ2ZinVIxb86YF2eBngGhOsH12CRw1VVQOU2s-Zx6Z1_mb97mjexmg4JhfILuQ6jnFe77ZwrS-UAqoKbZQRLg156klYpx6szurhEvw7Tr3kRDh86z4)

```cpp
void copy_into(std::string &out, const std::string &in) {
  // if in is out, this changes what it loops over
  for (char c : in) out.push_back(c);
}

std::string s = std::string("abc");
// both arguments are s
copy_into(s, s);
```

```text
example.cpp:8:16: error: 's' overlaps another argument the callee takes as a mutable borrow; a write through it could change or free what 's' refers to [SCX0001]
    7 |   copy_into(s, s);
      |                ^
example.cpp:8:16: note: pass the object once
example.cpp:8:16: note: or copy what the call needs into a local first
```

**Example (unsafe): mutable global.** Any function can call `add` and reallocate `names` while its caller holds a reference into it. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.Tc7RioNADAXQ9_mKSwuLQqnsq4q_UtKZWIdqZslES1n23xd1WXwLN9yTnKP4cQ6MlixN0Xfu_J9k0yiPY7Kwt6Sdc1UFVk1ag-SNfhZvMQl8mscAZRrH5MkY0Vy2UNd7sd3mPxZCE-dmpdKzBuGl0Rh-IHlwBkHm6c56gfDCil6Z847tn7ZRrMMQLTfOLSkGUAiFT5INhzv4kBLfDqgqTPTeHLwGMgiUe9YMSw77N9evOQ-3O_lnIWXjsPHXns0Pt1X_LBv341wUw0RRil1eN4eLxYlO5dZWtlllR8ZEodjqvw)

```cpp
// any function can change it
std::vector<std::string> names;
std::atomic<int> hits;   // ok

void add(const std::string &n) {
  // may free what n refers to
  names.push_back(n);
  hits.fetch_add(1);
}
```

```text
example.cpp:6:26: error: 'names' is a mutable global or static; any function could change it while a caller holds a borrow into it [SCX0024]
    5 | std::vector<std::string> names;  // error: any function could reallocate it
      |                          ^
example.cpp:6:26: note: pass it as a parameter
example.cpp:6:26: note: or make it const
example.cpp:6:26: note: or, for a number, bool or enum shared across threads, use std::atomic<T>
```

**Example (safe): const where the function only reads.** `same(s, s)` compiles once both parameters are `const`, and `append` is called with two different strings. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.bZDBboMwEETv_ooRUStQUXMnJV-Si8FLsUp2kb0ERVX_vaY0FY1y9M4b78zuPLfD5AhvbVTn5Wh2f5OowfP70ZiLeAc7jsQuT1RVrQqeZdISrXBU_Jt7LvBpgKTjpYbng_kyZr__ZYXRiPYVLF_B07mhAOkQexvIJSkEmSPO9gq5UBjs-GoakQHRnil_sM4-DNGsGQLpFBgWdY3mJ4dnTZ97zldga4qot-88s02bFYc7Su8pR91KpYryUUFngfNdR4F4SbVQMcm3G5bQLc7ktU83aC1jDl7ptm9MRu3y7MmdOCvX_skci2Ip8g0)

```cpp
void append(std::string &out, const std::string &in) {
  out += in;
}

bool same(const std::string &a, const std::string &b) {
  return a == b;
}

// ok: two different strings
append(s, t);
same(s, s); // ok: neither can write
```

**Example (safe): an atomic counter and a const global.** Neither global can free memory a caller is borrowing. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.Rc7BbsIwDAbgu5_iF1xaaQJxbVlfBYXUNNZSR0pc0Dbt3RFttt0s2_9n70V9XEbG2VmaxQ-0_-sUy6LTQHQ8In10cHhkMYYPTicusMDQZb5yfoPynTNumblg5jnlTyo2dt2mnkVtQBAr_T_mkxbDFNPVxZqvMm2jFdiewJSZ7VW8Yxc4xrTriUQNdyliTYtvwnrgcGPz4eLGsTm1PQGZbcmKYs7EX7wrtn7T_IqHIl_ctG1PP5s4O9EK1my98dp4Ag)

```cpp
// ok: a write changes the number, never frees memory
std::atomic<int> hits;
// ok: a const global never changes
const std::string greeting = "hello";

int visit() {
  hits.fetch_add(1);
  return static_cast<int>(greeting.size());
}
```

Only the signature counts, so write `const` wherever a function only reads:

| Code | Safe C++ |
|---|---|
| `g(x, x)`: two mutable references to one `int` | error |
| `h(x, x)`: a const and a mutable reference to one `int` | error |
| `c(x, x)`: two const references | ok |
| `k(s, s.a)`: the whole struct, and one of its fields as mutable | error |
| `g(s.a, s.b)`: two different fields | ok |
| `g(v[0], v[1])`: two elements of one array or `std::vector` | error |
| `int &r = v[0]; v[1] = 7; r = 5;`: not a call | ok |

See also [views that overlap inside a container](safe-cxx-details.md#views-that-overlap-inside-a-container) and
[functions the library calls](safe-cxx-details.md#functions-the-library-calls).

<a id="cxx-3"></a>

### 3. An object shall not be freed, moved or reallocated while a borrow of it is in use

**Rule:** Once something may have been freed, moved or reallocated, every reference, pointer, iterator and view into it is dead, and using one is an error.

This is where the rules depart from Rust. Two names may point at the same object, and both may change it, as long as
neither frees, moves or reallocates it while the other is in use. Breaking this is commonly called *invalidation*. Rust refuses the two names;
[these rules refuse only the invalidation](#compared-with-rust-and-carbon).

**Example (unsafe): a reference kept after the vector grows.** `push_back` may move the elements to a bigger buffer, so `r` points at freed memory. Writing `v[1]` first is fine: it doesn't move anything. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.XY7bCsIwEETf8xUDghcQr4hQrT8iIrHdatBuZLOJiPjvEiw--DpzDjM9x9Ut1oRtokq97IxxrGit4-EILwMErYviW24d6w4JJV7zMRbvjQEy3ReUSPvZIQfTKfy1wEOcOj7DMuhGLbGisjxQtD4R9EI4xaYhMUDazw8ose7s1j7_IQju3rGGPOezMrnHcDmebHUdLkedSCJeCghcQAxUwzZKgh9pgHx0lXEhjcLd6bf5AA)

```cpp
std::vector<int> v = {1, 2};
int &r = v[0];
// ok: can't move the buffer
v[1] = 7;
// may move the buffer r points into
v.push_back(3);
r = 5;  // use after free
```

```text
example.cpp:5:12: error: 'r' points into 'v', which a later call may move or free before 'r' is used [SCX0004]
    5 |   int &r = v[0];
      |            ^
example.cpp:9:5: note: this call may move or free what 'v' holds
    7 |   v.push_back(3);  // may move the buffer r points into
      |   ~~^~~~~~~~~~~~
example.cpp:11:3: note: 'r' is used here; keep an index instead of a reference, iterator or view, or take it again after the call
    8 |   r = 5;           // error: r is used after push_back
      |   ^
```

**Example (unsafe): growing a vector inside a loop over it.** `push_back` may move the buffer the loop is reading: a use after free. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.RczLCoMwFITh_XmKgUIbQapuvb1KiZpgqCaSxINFfPdiXXR2PwPfzdh-WgeFmlUfnW_J2IhZGisS7ASEOJTl9dXGxhaMBnueojgqArIMk3NLgGPlwY-AbtVaeQK08xCndt9QghMCAKMhNjQN8qt_wiw_mB0rxFHGP3COn8saxlcn-7cokooO-gI)

```cpp
std::vector<int> v = {0, 1};
// loops over v's buffer
for (int &x : v)
  if (x == 0)
    // may move that buffer
    v.push_back(1);
```

```text
example.cpp:5:17: error: the range-for loop's iterator points into 'v', which a later call may move or free before the range-for loop's iterator is used [SCX0004]
    4 |   for (int &x : v)
      |                 ^
example.cpp:8:9: note: this call may move or free what 'v' holds
    6 |       v.push_back(1);
      |       ~~^~~~~~~~~~~~
example.cpp:5:15: note: the range-for loop's iterator is used here; loop over indexes instead, or collect the changes and make them after the loop
    4 |   for (int &x : v)
      |               ^
```

**Example (safe): a list keeps its elements, and borrowing again after `push_back`.** A borrow ends only where its memory may be freed or moved. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.ZY_NasNADITveoqBQHFoiftDe7Bjv0gpZW3LZMl6t2jlLSXk3cs6caD0NkIzo08b63s3D4y9s1Fb2tzmxL0GaYmsV0zG-mKLEwFRh6rK5r312sKhwenpAc_nmoDsvRutREUDtxsleC22eVOWCMcKBjkKz4kFU0gcYTWCHU_sNRLgdl9zPHx2pj8WL0t07Xutab1_gbsQpD8EZYnJ_CzV0AOjm8eRhYD0r_eK1AWR8M0DzKgsuLnWdwQN0vvjR45k_bYI1ln8Fe0eUtOZfgE)

```cpp
std::list<int> l = {1, 2};
int &first = l.front();
// ok: a list never moves its elements
l.push_back(3);
first = 5;

std::vector<int> v = {1, 2};
v.push_back(3);   // may move the buffer
// ok: borrowed after push_back
int &r = v[0];
r = 6;
```

Some container calls end only iterators, because the standard says they don't move or free any element: inserting into
`std::list`, `std::map`, `std::set` and the unordered containers, pushing at either end of a `std::deque`, and an
unordered `rehash`. A reference, pointer, span or string_view into an element stays valid across them.

<a id="cxx-4"></a>

### 4. A borrow shall not outlive the object it points to

**Rule:** A reference or view can't outlive what it points to, and a function that returns one says in its signature which parameter it comes from.

These are commonly called *lifetimes*, and the reference, pointer or view is a *borrow*: it uses an object it doesn't own.

**Many lifetimes are inferred.** Where the compiler can't work one out from the code, you write a
[lifetime annotation](annotations-cxx.md) that names it, as Rust does with `'a`. Every caller is checked either way.

| The function or class | Its lifetime |
|---|---|
| Its body is in this file | inferred from the body |
| A declaration with one argument | inferred: the result borrows from that argument |
| A declaration with several arguments | inferred: the result borrows from all of them. Write `[[clang::lifetimes(...)]]` to name only the right ones |
| A class with one borrow | inferred from its constructor |
| A class with several borrows that end at different times | written: `[[clang::lifetime_params(...)]]` |

**Example (inferred, unsafe): returning a borrow of a local.** `before` returns the part of `s` before `sep`. The compiler infers from its body that the result borrows from `s`, so `before(trimmed, "=")` returns a view of `trimmed`, which is destroyed when `dangles` returns. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.fZBRbsJADET_9xQjkKpEjZL2FxqO0CtUm8SBFYk3sjcgWvXu1UJoKdD-WWN55nnmjutubAgvGsTxemXmV8rbztF-ZUxR4NXDMvtgg_O8QNgQhHTsApzCYnBUE3wLXUJpiKLn7gAlK_WGGrRecqOhWSwurFFR64WS2rMGXGzxoBnuqTSk-DCAUBiFcW2YaJrrWGmQ5CmD5q3jJolH6dJ8mtv8LR3uhXeO6ZRzKce_SszK2dIARYHWMf1qovIifj993orvEY1-aKdvo5hFtz-gGsvrjvR_sKKARedr2-G0vIIN4vqeGpRHhnMpz-nETiJe7sIfuafrG_RJz2ILJ3rHAb11nNz2ZWNb23I3y1DFEXGO-ZNnLN-mubp3SlI8fv9dnbUY8AU)

```cpp
std::string_view before(const std::string &s,
                        const std::string &sep) {
  return std::string_view(s).substr(0, s.find(sep));
}
std::string_view dangles(const std::string &line) {
  // a local string
  std::string trimmed = line.substr(1);
  // a view of trimmed, which ends here
  return before(trimmed, "=");
}
```

```text
example.cpp:19:17: error: stack memory associated with local variable 'trimmed' is returned [SCX0215]
   16 |   return before(trimmed, "=");  // error: the result borrows from trimmed
      |                 ^~~~~~~
```

**Example (inferred, unsafe): a view of a temporary.** The temporary string is destroyed at the end of the line, so `t` points at freed memory when it is used. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.ZY7bCoJAEIbv9ykGJVghtG6tfJIgzJ10QEfZnS0yevc2rAj2bvj-06TETe8Nwr5xYmisVPojTixxG5PTlfBWKRUCZfmHIJyDjqjL4KEALIq3DC53_hxkvc126qkUscBQE-vFVRQgHYLgMI22tndANg46tBjEeBAO0ahOADpKslC_1IGpue3RfQum4JKLTlazP3KyBskdzaiXwOfLzfu3Fw)

```cpp
std::string_view trim(std::string_view s) { return s.substr(1); }

// the temporary ends here
std::string_view t = trim(std::string("  hi"));
// t dangles
std::printf("%zu\n", t.size());
```

```text
example.cpp:9:29: error: temporary object does not live long enough [SCX0215]
    8 |   std::string_view t = trim(std::string("  hi"));
      |                             ^~~~~~~~~~~~~~~~~~~
```

**Example (unsafe): pointer field.** `last` can outlive the string it points to, and nothing at a later `*last` shows it. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.LYwxDsIwEAT7e8VKNEAT6gRoeInlWLGl44x8ZyKE-DsnQjma2d0VidznhLNaK7JciYYBUi07QMNLkesKrk5HDmrg8kxKXvdouIWYE94ExCou1eZx3J7--QXSmR_WJvpMREUM91Bkf_itWrLeBCeX9AU)

```cpp
// nothing says how long *last lives
struct Cache { const std::string *last = nullptr; };
```

```text
example.cpp:4:35: error: field 'last' borrows memory the struct doesn't own; Safe C++ needs to know how long it lives [SCX0014]
    3 | struct Cache { const std::string *last = nullptr; };
      |                                   ^
example.cpp:4:35: note: keep the borrow as a reference: declare 'last' as [[clang::lifetime(src)]] const std::string &, annotate 'Cache' [[clang::lifetime_params(src)]], and give it a constructor that takes what it borrows
example.cpp:4:35: note: or store an owning type: std::string, std::vector, std::unique_ptr
example.cpp:4:35: note: or store an index into the container it points into
```

**Example (inferred, safe): a view used while its string lives.** The compiler infers that the result of `first_word` borrows from `s` and is used while `s` is alive. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.ZY_dagIxEIXv8xSHldYsyK7X_j1FLwXRTbYOxKTMTAwoffdixSWll3NmvsM3M4pDyM5jM4g6SjszmxJRpvj5PzlcyZedMX2Pj7MHe8lBcUrMqQhGThdIZ0TdalUBGIlFDyWxs0OKoqgu8C4t7gZgr5ljvfqFrbSd5JMo2-UC0o0UnZ1j3rZr820MRcXlSNE-S-piwbaebXP2ISSUxME17doAfT-5y1_46V2wrd3lBQlEKQQcA139C_xiijra5u2W97FZoHRCN28fntNzy4fzDw)

```cpp
std::string_view first_word(const std::string &s) {
  return std::string_view(s).substr(0, s.find(' '));
}

std::string s = std::string("hello world");
// borrows s
std::string_view w = first_word(s);
// s still alive
std::printf("%zu\n", w.size());
```

**Where a lifetime can't be inferred, you write it.** The next two examples do.

**Example (written): a function says what its result borrows.** There is no body here to infer it from. `return = text` means that the result borrows from `text` and never from `key`. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.dY_BasMwEETv-opBoUUG09zdNj-S5iDL61jYlowkkyal_96NkhQXXIFAzM7MW22sM8PcEN5MTI31O7H5VWIK1h13Quz3ZtDuWFWDbSnZkaIKlObg8I5En6k4HITxLiZwR1XdcnierOnVin6NlAL_nJVAT-fiVQjrEkZtnSrwxfGl5VrJyywkJaMfKQ8kh4HtFr6vkDpCoDgPCbUPwZ8i2uDHbCwRPRgGox1qgmZ1nHzQ4SxWF9PMzL-8p5d47pHFg0xMCjd4XtXGZXmJU2dNB3JNREeB1mn1g_aH47k0yKKEzrA8m3iUWiWfLjP4fjjJ45doL6TYWN9f7P8WPw)

```cpp
[[clang::lifetimes(return = text)]]
const std::string &pick(const std::string &text,
                        const std::string &key);

std::string text = std::string("some text");
// ok: the result borrows from text, so key can be a temporary
const std::string &a = pick(text, std::string("key"));
// error: the text is a temporary, which ends here
const std::string &b = pick(std::string("other"), a);
```

```text
example.cpp:13:31: error: temporary object does not live long enough [SCX0215]
   13 |   const std::string &b = pick(std::string("other"), a);
      |                               ^~~~~~~~~~~~~~~~~~~~
```

**Example (written): a class names a lifetime for each borrow it holds.** `Entry` borrows from two strings, and each field has its own lifetime. Returning `e.v` (from the caller's `name`) is fine; returning `e.k` (from the local `key`) is refused. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.vZHBasMwEETv-oohgWJR09zlOrd-RTBBkdeJkSwVSbYJIf9e5JTUrX3udXaYfbO7ba0yfU14VyHWrduz7VMJ0bf2vFSOQ0vjnrEQfa8iDgdlpD0LYdqGYtvR8VN62YVM0zXHIA2vKnzY6K-4MSztyZcsIdZCzDZAF6v278SFfUj2aU_GUaKmRvYm_ojL_HwlhENAZ5rnGLKB43Zn94KxBcXUDiXk1BAlTryq2KNlJzVlytkQ5_l4kTlW1BMv0in_ckjT09E1azlWdsSnW87lB89MyTZabDhekfzPM4BQPgin99iUlYa7HZwWGHBy3rsxoPGum8Y5xkurLogXgpLGkIcbbWCAp9h7C3obCnZfKaHp-s8VyHvnBfTvFoncOCVN2jDn1on7Cw)

```cpp
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  Entry() = default;
  Entry(std::string_view k, std::string_view v) : k(k), v(v) {}
};

[[clang::lifetimes(key = a, val = b)]]
Entry make(const std::string &a, const std::string &b);

std::string_view value_of(const std::string &name) {
  std::string key = std::string("k:") + name;
  Entry e = make(key, name);
  // ok: v borrows from name, which the caller owns
  return e.v;
}

std::string_view key_of(const std::string &name) {
  std::string key = std::string("k:") + name;
  Entry e = make(key, name);
  // error: k borrows from the local key
  return e.k;
}
```

```text
example.cpp:24:18: error: stack memory associated with local variable 'key' is returned [SCX0215]
   23 |   Entry e = make(key, name);
      |                  ^~~
```

[All the lifetime annotations](safe-cxx-details.md#writing-lifetimes-yourself).

<a id="cxx-5"></a>

### 5. Every access shall be in bounds

**Rule:** Every index is proven in bounds at compile time (in a `__bounds_proven` function) or checked at run time by hardened libc++; indexing a raw pointer is refused. If you build with another compiler, only the proven ones are safe.

**Example (unsafe):** a raw pointer doesn't know how many elements it has. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.LY5NDoIwEIX3PcVLTBRciHEJyEWMi7Gd2EackjLgwnh3i7h93_vbBLH95BjtzFZj6kwQhfqQXGGjjIpRXV2vsM2sw3Yu8TZAVYGQ6IUhZp0TPI2QiJ7lrj4b1vzStx9wxnxwpFSUTUaJdUqC4XK6NkuRJdkpbgzr2T7YmY_5HXlSkGKd-0eOTWZf)

```cpp
#include <vector>
int third(const std::vector<int> &v) {
  // a raw pointer has no length
  const int *p = v.data();
  return p[2];  // can't be checked
}
```

```text
example.cpp:4:18: error: a raw pointer from data(), begin() or end() is not allowed; nothing bounds the pointer [SCX0126]
```

The next three examples are one function, `get`, checked three ways.

**Example (safe): checked at run time.** Without an annotation, `a[i]` is checked against `a.size()` when it runs, and the program stops if `i` is too big. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.PcpBCsIwEAXQ_ZziQzctiN3XkouIyJCM7aCMkkwQFO9eQsHt43Vq8VGTYI7FU5JboO5P5cUWSM2xiPfF0zQ1muPTikPNA_iA3fUjV4cO-BIwjoirxLsk8MLaNh9b6Qe8VzGoI1crBGTxmg181suJfrQB)

```cpp
#include <cstddef>
#include <span>
int get(std::span<const int> a, std::size_t i) {
  // checked against a.size() when it runs
  return a[i];
}
```

**Example (unsafe): `__bounds_proven`, and not proven.** The annotation removes the run-time check, so an index the compiler can't prove is an error. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.PY3BCsIwEAXv-xUPvLSg9l5Lf0QkxCRtF3VTuhsPiv8ureB1GGZ2LOFeYkIX1GJMQ0-7P9LZS09NA8lYihyMHwlhSuGmYIFNrBiKBOMs5Nw1F4nq5iU_kxCLYUxWqcW2XUtdyKIGFuvh9_hxfiVn4BpvAraTTSwjtoiC0cEfV6uqCViSlUXgz3w50Ye-)

```cpp
#include <cstddef>
#include <span>
// no run-time checks in this function
__bounds_proven
int get(std::span<const int> a, std::size_t i) {
  // nothing proves i < a.size()
  return a[i];
}
```

```text
example.cpp:7:10: error: Safe C++ cannot prove 'i < a.size()' for 'a[i]' [SCX0228]
```

**Example (safe): `__bounds_proven`, and proven.** A test before the access is the proof. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.PYvdCoIwFMfv9xR_8EYhsmu1vUjEmNuMA-tsuGNB0buHSd7-PipiFxcfMLgi3odJq2pHJVvWypgxLeyLyXN6BFbEgluQuojvujUZXOIiIBYNe8DG6RWMgBq8FdC2-M0FhAH2uNq6wRhieiqAJtQEfd5NgznIMjNO_Xa7dM8UQ4EkWORoiRGT9Qr_0l7o2quP-gI)

```cpp
#include <cstddef>
#include <span>
__bounds_proven
int get(std::span<const int> a, std::size_t i) {
  // proves i < a.size() below
  if (i >= a.size()) return 0;
  // compiles to a plain load
  return a[i];
}
```

<a id="cxx-6"></a>

### 6. Memory shall be set before it is read

**Rule:** A variable can't be read before it has a value, or after it was moved from.

**Example (unsafe):** `s` is set on one path only. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.LY0xDsIwEAR7v2JKp4qpTfhLCkMswQXFjjBC_J21iHTF3N7tbrZKyTfzWdAGPg46lsg4YqsoVWlaBKymSTznugju7_59xTcuhIHCxClK21LdNztCduvO15KMxnkiuK9zveMxZ_P_ysMQom4_)

```cpp
int sign(int x) {
  int s;  // not set
  // set on one path only
  if (x > 0) s = 1;
  return s;  // unset when x <= 0
}
```

```text
example.cpp:4:7: error: variable 's' is used uninitialized whenever 'if' condition is false [SCX0218]
    4 |   if (x > 0) s = 1;
      |       ^~~~~
example.cpp:5:10: note: uninitialized use occurs here
    5 |   return s;  // unset when x <= 0
      |          ^
```

**Example (safe):** `s` is set on every path. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.LYwxDoAgEAT7e8WWUIE10b9QoFJ4GjgNxvh3Qe0mO5ONLMhxYhUrFI2LgIYZPayDMchBsDLCEdKJzcvcihGqYIDVb9i5uqUge2JkRzdRu1h8ZPU9_s429wA)

```cpp
int sign(int x) {
  int s = 0;  // set on every path
  if (x > 0) s = 1;
  return s;
}
```

<a id="cxx-7"></a>

### 7. Threads shall share mutable data only through locks or atomics

**Rule:** Two threads can use the same data only if it is read-only, atomic or guarded by a lock.

**Example (unsafe):** two threads change `hits` at the same time. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.NY5BCsIwFET3OcWAIC1d1HWrXkRchCSSLzaBnx-7KLm7idXlY5g3c6BgXtk6nMWz0_aq3pEsTMxBuh6bAigIPEnCBae58jhiZRKX8OC4QIco3jH2fs2T2Gl67gjpbsdWvmP7SoZhRumb5k9Vx9pU20riIaoo1RYXTeF3gJ1kDm28qA8)

```cpp
#include <thread>
void count() {
  int hits = 0;
  // writes from another thread
  std::jthread t([&hits] { hits++; });
  hits++;  // races with t
}
```

```text
example.cpp:5:18: error: '[&hits] { hits++; }' is handed to a thread that does not own it; the thread may outlive what it points to [SCX0033]
```

**Example (safe):** each change is one atomic step. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.Lcs7CoAwEIThfk8xYKOkiHUU7yJJwAXdiNnYiHf3WQ7f_BWLn0uI6EdNC_uBsgbnvtGz6ICJNXdkLZJEfICscaU9cYBPRbRucBDepzEdnUR3iWVk-WWLWjZB-9gF)

```cpp
#include <atomic>
std::atomic<int> hits;
// one atomic step
void count() {
  hits++;
}
```

<a id="cxx-8"></a>

### 8. Every allocation shall have one owner, which frees it exactly once

**Rule:** Every allocation has one owner, which frees it exactly once, so `new` and `delete` by hand are refused.

**Example (unsafe):** nothing says who deletes `p`. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.LY3BCoMwEETv-Yo5ainYnqUfI2ZbF-yubDaGIv33Jtjj8Gbe7MoRz67HEYBhgKgvLC-k6ZNQFkWklZwS2GuBxXHZ8IBQaaG79-O5mzWvEZYFXnimK9RqaSer-FRgG8M3hKZ4Tyz_SyPPJrg19gM)

```cpp
void f() {
  // nothing says who deletes it
  int *p = new int(1);
  // could run twice, or never
  delete p;
}
```

```text
example.cpp:3:12: error: 'new' is not allowed; a raw owning pointer could be freed twice or used after it is freed [SCX0048]
```

**Example (safe):** `p` deletes it, once, when it ends. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.LYzBCsJADAXv-YoHXtpT9Vprf0UWEzHYzeo2UUT8d1fwNsPAbNROS7BgypJLfc30KMo4dz3eBAwDWBZxYTwvYrhBjNcWUnhpdsDqPI45XeUYpveQSc3nbtfv6UPUGDmp_W9VPKph-2tf)

```cpp
#include <memory>
void f() {
  // deleted when p ends
  auto p = std::make_unique<int>(1);
}
```

<a id="cxx-9"></a>

### 9. Checked code shall not break an invariant that unsafe or library code relies on

**Rule:** Data that `__unsafe` or library code relies on can be changed only through that code's own functions.

**Example (unsafe):** `Samples::get` is `__unsafe` and trusts `size`. If any code could change `size`, `get` could read out of bounds. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.XY7NDoIwEITvfYo5CU2M4BXiU_gApJSCTWBr2Fajhne3_GiMp83ufDOzulfMqKpArFqDsxquvWG8xDXUvdWFALIM67IHOyh6ODLQiqAvijoD6yNkyYPt0-CEvFxNfgzsGcl8TjakMz6dp5XQjtiXYipFZMndF01iNKphuODhWtQuUMPi5myDNv08t2MZHwT4sDUe8zyWTkLM0RtVFP9di2c0PowE-8UHZSmVv9oS9QY)

```cpp
class __unsafe Samples {
public:
  // public, so anyone can change it
  int size = 0;
  // trusts 'size'
  int get(int i) const;
};
// now get() reads out of bounds
void f(Samples &s) {
  s.size = 1000;
}
```

```text
example.cpp:10:5: error: a field of an __unsafe class reached from outside the class is not allowed; its unchecked code relies on its fields changing only through its methods [SCX0090]
```

**Example (safe):** `size` is private, so only the class can change it. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.XY6xDsIgEIb3e4qbTLtY5zYOjm4mPkCDeK1ECg0HHTR9d68VNZGEXIDv5_-0VczYtsmx6gjPahgtMT5hTBdrdA2IVYV3opGRzYNQ-xBIR7mfvLmitqRCUUoAZa3EHneNnGbZxkXsKRbLNKVkHccGYAxmUpHqTPxScwPS1nsxiLfgU3-TSXg4HWFt64qP4IbfnbzNBhIGWH7LRF3_F698oJiCQ_PFB2Vc9s9viwe8AA)

```cpp
class __unsafe Samples {
public:
  // keeps size correct
  void clear() {
    size = 0;
  }
  int get(int i) const;

private:
  int size = 0;
};
// goes through the API
void f(Samples &s) {
  s.clear();
}
```

<a id="cxx-10"></a>

### 10. A pointer that may be null shall be checked before it is used

**Rule:** A pointer that may be null is tested before it is used; where the compiler can't tell, the program stops instead of using it.

**Example (unsafe):** `p` is empty, so `*p` reads through null. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.LYyxCsMwDER3f8VBl7YU0jkO-ZVSYgUMtuIq0hBC_71KyXDLvXt3yTwVS4ShUl1kG0NmxXy9YQ9A14Fq0-2BdQFbKd6tmvreOH-MXk1l8P2IFp0IqQnj3uIhHnMkEpo9PFH4hv93fWc-70_hGZ39AA)

```cpp
#include <memory>
int f() {
  // empty, so null
  std::unique_ptr<int> p;
  return *p;  // null dereference
}
```

```text
example.cpp:5:10: error: dereferencing 'p', which may be null here is not allowed in Safe C++; check it first (if (p)), or give it a value [SCX0216]
```

**Example (safe):** `p` is tested first. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.RY3BCsIwEETv-YoRQWMR6rkt_RUpbYILyTZuNgeR_nuDCt6GeY-ZI_EcyuIwRBdXeY2GWOHtvHJWZF26rjA9i7snlaGyEad0wdsAbYvJqxPog_IVCZT5rOASQqXkYQ_VFKdFGLe-dr_cpN5s5nMUJ2L7nfuLm9kB)

```cpp
#include <memory>
int f(const std::unique_ptr<int> &p) {
  // after this, p isn't null
  if (!p) return 0;
  return *p;
}
```

<a id="cxx-11"></a>

### 11. Undefined behavior shall not occur

**Why:** Safety depends on knowing for certain what code will do. Undefined behavior is a black box: the standard
lets the compiler do anything once it happens, so nothing about the program can be proven after it.

**Rule:** Code whose behavior is undefined is refused. Where that depends on a value known only when the program runs, the program is stopped there.

**Example (unsafe):** a division by zero. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.09dXKM1LSU3LzEtNUUhKzUgsy8wv4srMK1FI0wCRFZoK1VwKCkWpJaVFeQoVCvoKBtZctVxgFbmJmXkaKPJgOQA)

```cpp
// undefined behavior
int f(int x) {
  return x / 0;
}
```

```text
example.cpp:3:12: error: division by zero is undefined [SCX0226]
```

**Example (safe):** `y` is tested first. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.09dXqFTILFbISy1LLVIwUMhILUrlyswrUUjTAJEVOgogqlJToZpLQaEotaS0KA-owdYWqNQeiK0UKhSAJlhz1XKBdeUmZuZpoCg2AMkBAA)

```cpp
// y is never 0 here
int f(int x, int y) {
  return y == 0 ? 0 : x / y;
}
```

<a id="c"></a>

## Safe C

In Safe C an owner is an `_Owned` pointer, and every other pointer is a borrow.

<a id="c-1"></a>

### 1. Every memory access shall be strongly typed

**Rule:** Memory is read only as the type it holds, so a pointer can't be converted to a pointer to an unrelated type.

**Example (unsafe):** a pointer to a struct turned into a pointer to another type. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TY5LCgIxEAX3OcXbzQdhXAxuBq8wV5DEtBrIdCTp-EG8u4mD4LLpKl4lifkomIMlvBTgWNAf5uy9Np7A9JBJvSd1C87i1KY_vOfuqwwD5EJIeiGYp1DaQCdocF4MxQL4wGf0xknCHu16dTytKoc7mjrT4BrKejEF2tpIKWE3Fuhn7sZSolQtXLTjtiatBZEkR8a2_j8)

```c
struct Node { int *_Nullable next; };
void f(struct Node *n) {
  // the same bytes, as a number
  long *bits = (long *)n;
  // now 'next' points at address 64
  *bits = 64;
}
```

```text
example.c:4:16: error: converting 'struct Node *__single' to 'long *' can treat memory as the wrong type [SC0038]
```

**Example (safe):** copy the bytes instead of casting the pointer. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.LY3bCoMwEETf8xUDBYkgte8t_ReNm7pgLiSraEv_vQn2bZgznLmwN8s6ER5ZEvvXdX4qu4RBMLJkzV6wt_go4GztvcS-hwmRKUNmwngI5Q4-IIaypwQzZCkzR87EQze2Q7N3yPymYLVt2-pIJGvy1fdVqt64gb3eAk_n3Z_fKv8B)

```c
#include <string.h>
float bits(int x) {
  float f;
  // copies the bytes, no pointer cast
  memcpy(&f, &x, sizeof(f));
  return f;
}
```

<a id="c-2"></a>

### 2. A function shall have exclusive access to any data it changes

**Rule:** Two arguments can't refer to overlapping memory if the function can change what one of them owns. Inside a function, two names for the same memory are safe because of rule 3: a use of one name after the other invalidates it is refused.

Two names for the same memory, where at least one can write, is commonly called *mutable aliasing*.

**Example (unsafe):** `grow` may free `b->data` while it still has `x`, which points to the same memory. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.lY5BDoIwEEX3PcVfUqKpa0lceAA9AmmlGBJoTWkFY7i77ZQQXbqbzH__zQiB-joZ3RxxDi1ap_WIRnrJRu_CzdP2zYDOeJQZRX0JfS9Vr4ms2FIxITDIF_Wh9icyPG3X4O7sVHy5SrVbXZtk5tSf8bAxGVNsoXK9_e1y-oWc0bMeivWF_XGNHEXiuaq2cSZLggfZmbwj0mkfnMEh5R8)

```c
// _Owned: Buf frees data
struct Buf {
  int *_Owned _Nullable data;
};
// may free b->data
void grow(struct Buf *b, int *_Nullable x);
// x points into b
void f(struct Buf *b) {
  grow(b, b->data);
}
```

```text
example.c:9:3: error: two arguments of 'grow' reach the same owner and it may change one; make that parameter 'const', or pass a copy [SC0016]
```

**Example (safe):** pass the value. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.hY5BDoIwEEX3PcXfCUQDa0k08QB6BNJC0UZsTZkCxnB320o0rtxN5v_3ZnqyriYcXIsnA5QmZNVp1LJBdXRdx0Un0XDiJZtLlucgfpU9OGpzf8C0oIsMFBuManC2Zkz6rzIT66ic0siGGDXXK_LbgXfKiz29wO0vmcaHotFbxGYXvsDeJ8u4ReG1M_t3OnqSUEpF-RmniIbGjSv93sWmleSsRhHyFw)

```c
struct Buf {
  int *_Owned _Nullable data;
};
// takes a copy of the int
void grow(struct Buf *b, int x);
// grow can't invalidate it
void f(struct Buf *b) {
  grow(b, b->data ? *b->data : 0);
}
```

<a id="c-3"></a>

### 3. An object shall not be freed, moved or reallocated while a borrow of it is in use

**Rule:** Once memory may have been freed, moved or reallocated, every pointer into it is dead, and using one is an error.

This is where the rules depart from Rust. Two names may point at the same object, and both may change it, as long as
neither frees, moves or reallocates it while the other is in use. Breaking this is commonly called *invalidation*. Rust refuses the two names;
[these rules refuse only the invalidation](#compared-with-rust-and-carbon).

**Example (unsafe):** `p` is read after the `free`. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TY_LDsIgFET3fMUkbtomPtbWR-IH6MZ9A3IbiUgbuOjC-O9SWo1bZs5h7sy4i42asAmsrVGL604sl2hOT0d6jUNs0XqiAC1ZisA-Xji_vgRgHKMaq2iO0VqpLOVmLd61GOK2-GMqVWYufdBDdd53z0n8df0kPbZQ893oysQ4wzCk0wjE4ZuDO7jEpdrQKZqzvFExhWU54J44epeke1Q91ljVgzEGgmyZfObEW-TFd2lc8eiMHrdO6CpdJD4)

```c
#include <stdlib.h>
// _Owned: Buf frees data
struct Buf { int *_Owned _Nullable data; };
int f(struct Buf *b) {
  // p borrows data
  int *_Nullable p = b->data;
  // frees it and sets b->data to null
  free(_Take(b->data));
  return p ? *p : 0;  // use after free
}
```

```text
example.c:9:10: error: 'p' is tested after '_Take' on line 8 [SC0001]
```

**Example (safe):** read it before the `free`. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TY7LbsIwEEX3_oorsWgS0cKaV6V-AN2wj-x4LEYYJ7LHIIT49-aliu3cc-7cBYfGZ0vYJbGezdf5oFYr1L_3QHaDn-zgIlGC1aJVkpgbGa9PBXAQVBOK-pi918bTSG7Va6uG2BVvTmXKN-9f6LCH-TxMHtC_j6QtDLk2EuRM44TZcxyT9EKHb1QdNlgPzgAU9UlfqJibynLu0mja7rFEasHykZCEvcdNe7Y9EElyDFNrP1qNo6-aQ3Fr2U5zZ2Y95H8)

```c
#include <stdlib.h>
// _Owned: Buf frees data
struct Buf { int *_Owned _Nullable data; };
int f(struct Buf *b) {
  int *_Nullable p = b->data;
  // read before the free
  int first = p ? *p : 0;
  free(_Take(b->data));
  // a copy, so it's still valid
  return first;
}
```

<a id="c-4"></a>

### 4. A borrow shall not outlive the object it points to

**Rule:** A pointer can't outlive what it points to: not a returned address of a local, and not a pointer kept after its owner is gone.

These are commonly called *lifetimes*, and the reference, pointer or view is a *borrow*: it uses an object it doesn't own.

**Example (unsafe):** a pointer to a local, which ends when the function returns. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TY3BCsIwEETv-Yo5iRWh9hz6MaHZ2qDuSjZKoPTfuykevM57M5O44DKfv5Jih9UByYKKEYNH30MYZSFoCdPDoCUVxFGxUKYrVA78FmtRRgx8f5KamKl8MuNUvduca5uvkPjv5ifcGt8B)

```c
int *f(void) {
  int x = 1;  // on the stack
  // x ends here, so the pointer dangles
  return &x;
}
```

```text
example.c:4:3: error: this returns a pointer to 'x', which ends with the function [SC0011]
```

**Example (safe):** the value is returned, not its address. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.y8wrUUjTKMvPTNFUqOZSUMgE8isUbBUMrYGcotSS0qI8hQprBX19KKdYIVEhOb-gkquWiwukNjcxMw9JO1SHgTVQHgA)

```c
int f(void) {
  int x = 1;
  return x;  // returns a copy
}
```

A borrow that crosses a call can be described with `_Noescape`, `_Until_next_call`, `_In_pool` or `_In_pool_of`.

<a id="c-5"></a>

### 5. Every access shall be in bounds

**Rule:** Every access is proven in bounds at compile time (in a `__bounds_proven` function) or checked at run time against the pointer's bounds; a pointer parameter or field without a count points to one object. If you build with another compiler, only the proven ones are safe. [How bounds checks work](bounds.md).

**Example (unsafe):** `p` points to one `int`, and the code reads the third. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.VYsxDoAgEAR7XrGl2pyx5SnGQgUjhXcEDhvj30U7i0k2sxkiREQJrBkqEPao21Sge0iuWYWzvg5dbHEZIHktiRHHYbIgghSFbFiksMvmNl98zIGbU4L7Nb2t_wM)

```c
// p points to one int
int third(const int *p) {
  return p[2];  // out of bounds
}
```

```text
example.c:3:11: error: array subscript on single pointer 'p' must use a constant index of 0 to be in bounds
```

The next four examples are one function, `get`, checked four ways.

**Example (safe): checked at run time.** `__counted_by(n)` says how many elements there are, and `a[i]` is checked against it when it runs. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.JYtRCsIwEAX_9xTvsxUhB_AoUkJMl3YRXkqyQUS8e4l-zTAwISDhKEZv8AJimBgdm_qUC5uPhEuMuXS6rvHxnjgjXX-df9iMjwAhIO-an7oibcnGTLx2JcxRO5sAVb1XIt1tuclXTg)

```c
// a points to n ints
int get(const int *__counted_by(n) a, int n, int i) {
  // checked against n when it runs
  return a[i];
}
```

**Example (unsafe): `__bounds_proven`, and not proven.** The annotation removes the run-time check, so an index the compiler can't prove is an error. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.JY1BCsJAEATv-4o-JqLsA_QnIkOyGZNB7JXd2YCIf5fEU1N1qI4RzCiNJ7enIi2aHhVG-GIV98bklhlExtw4VXmVvCqD0TGrdymzOjY6iKTc6DrJ-O7YYzjunv-xHp8AFPVWiOFqtzMQt3NfjDP2boXhAoZv-AE)

```c
// no run-time checks in this function
__bounds_proven
int get(const int *__counted_by(n) a, int n, int i) {
  return a[i];  // nothing proves i < n
}
```

```text
example.c:4:10: error: Safe C cannot prove '0 <= i && i < n' for 'a[i]' ('a' holds 'n' elements) [SC0031]
```

**Example (safe): `__bounds_proven`, proven by a test.** The test before the access is the proof. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.NYzBCoJAFEX38xVnqRHkXu1HIoZRpxiY3hNnLCL791BpdbmHc6-1nc4yJDtO-vRigmTuPhe9Ssqs7WBtr7NkP9juXUiJO25c9gglHwOnE9tDoqJpCTQInY_6MhBuFCupWBYC5xYpmXyeJ6Gq93WvjzFEn8iKY4wuCFHdYPib7hKutfmaHw)

```c
__bounds_proven
int get(const int *__counted_by(n) a, int n, int i) {
  // proves 0 <= i < n below
  if (i < 0 || i >= n) return 0;
  // compiles to a plain load
  return a[i];
}
```

**Example (safe): `__bounds_proven`, proven by a precondition.** `_Pre` moves the proof to the callers: `get` doesn't test anything, and every call of it has to prove `0 <= i && i < n`. Without the test in `first`, its call is the error "cannot prove '0 < n', which 'get' requires of every caller". [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.jdDBCsIwDAbge5_iP41VBptXN9_Bu0jZukwLIx1tNxjiu0tXRQ8ePIUkkHxJWYIWcit0O47kMDm7kEeF5giDBiyU6uzMvVdbi4XhgCuFXFv2ATHbKaXtzIF61a05S7TFVucUjBQAoE6O8tfcLEvDJe4CcBRmx2jP5lIDZZkQjG5FuBEmR9pyb4KxLB7iJ2gwzv9FShvNgJzRYC_fy6v6A4nXtUXkV_IbdIhvQTQ8AQ)

```c
// every caller proves 0 <= i < n
__bounds_proven
int get(const int *__counted_by(n) a, int n, int i)
    _Pre(0 <= i && i < n) {
  return a[i];  // proven by the precondition
}

__bounds_proven
int first(const int *__counted_by(n) a, int n) {
  if (n < 1) return 0;
  return get(a, n, 0);  // proven: 0 < n
}
```

[`_Pre` and `_Post`](annotations.md) are in the annotations list.

<a id="c-6"></a>

### 6. Memory shall be set before it is read

**Rule:** A variable can't be read before every path has given it a value.

**Example (unsafe):** `s` is set on one path only. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.LY3BDoMwDEPv_Qofy4ly7uBfkFYg0pYiWkbRtH_H1ZByeHFiWzQjyaxWCKXB1wAVk0fbQiMpZGpcCIjKCVjHvBBeZ_2eYAsGuAYJPTpPbQt53_QO2bU6jyUoCh49nPkZUzveo6j9RHn-a2-T87xf)

```c
int sign(int x) {
  int s;  // not set
  // set on one path only
  if (x > 0) s = 1;
  return s;  // unset when x <= 0
}
```

```text
example.c:4:7: error: variable 's' is used uninitialized whenever 'if' condition is false [SC0018]
    4 |   if (x > 0) s = 1;
      |       ^~~~~
example.c:5:10: note: uninitialized use occurs here
    5 |   return s;  // unset when x <= 0
      |          ^
```

**Example (safe):** `s` is set on every path. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.LYwxDoAgEAR7XrElVmBN9C8kol7hYQAJxvh3Qe0mO5MlToi0sKQKpcMlgIYRA7SBUoguwTNcduHEbtPaihmyYITu3rA3dQsuHYERjbiFaBebJZbZ0_S9_l43_wA)

```c
int sign(int x) {
  int s = 0;  // set on every path
  if (x > 0) s = 1;
  return s;
}
```

<a id="c-7"></a>

### 7. Threads shall share mutable data only through locks or atomics

**Rule:** Two threads can use the same data only if it is `const`, `_Atomic` or guarded by a lock.

**Example (unsafe):** two threads can change `hits` at the same time. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TcyxCsMwDIThXU9xY0MGd8_TKLbAGiqDrCSEkHcPLh26HXzcnxJ6ZZeC9YTs4ieiunChHhyaoRaoGn2hlBBH-3FHZoNzFtqbFuS2WbzGnHARvpd5XugmGoUPq_2pS2xueA9_AA)

```c
// shared by every thread
static int hits;
// two threads can race
void count(void) {
  hits++;
}
```

```text
example.c:2:12: error: 'hits' can be changed by any thread, so two threads could race on it; declare it '_Thread_local' (one per thread, the same as now in a program with one thread), '_Atomic', '_Guarded_by(lock)', 'const' if it never changes, or annotate it '__unsafe' if one thread sets it before the others start [SC0024]
```

**Example (safe):** each change is one atomic step. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TYtBCoMwFET3_xQDbiyCulcKPUkJScAP-lPMpBvx7iW66W54702j5tcSIubM4Jg29f3ylExH9Xi_LgI1YlHmSYYBySLuEpnxI9-kAT4VY1vnA4fgqrtuklOknjen9mf3yLIbxup_)

```c
#include <stdatomic.h>
static _Atomic int hits;
// one atomic step
void count(void) {
  hits++;
}
```

<a id="c-8"></a>

### 8. Every allocation shall have one owner, which frees it exactly once

**Rule:** Every allocation has one owner, an `_Owned` pointer, which frees it exactly once or gives it away.

**Example (unsafe):** `p` ends and nothing frees its block. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TY3LCsIwEEX3-YoLbloX1rWvT7CfUNJmSodOJ9IkBhT_3RQ3rg5cDufuWAdJjnAJ0Qn3h-lmnp4dxmpDjbcBmgYP-KwBcSL04oe5rKwR-67NSg7dPYnYXqiIVyxWilMFfpEfq-LV9dl8fhlSF5A5Tj5FWIwr0alQyM7GbMnFsv59rxTTqjiWgPkC)

```c
#include <stdlib.h>
void f(void) {
  // p owns the block
  int *_Owned _Nullable p = malloc(sizeof(int));
}  // p ends without a free: a leak
```

```text
example.c:5:1: error: 'p' still owns memory when the function returns; free it first, or give it away [SC0004]
```

**Example (safe):** `p` is freed once. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TY1LDsIwDET3OcVIbBIWlH2BI8ARqjRx1QjXqZqU8hF3J9mx8sjz_LwL4nj1hFPKnkN_GC_qEYPHoOsw-CigaTAjbpKQR0LP0d3LNkjGvrttQh7ddWW2PVMBz5gsF0an8KY46MIZ05aDYSHSs2mrr2YPelqX-YUojtRXqaqcbJC_3wvldREc29L_AA)

```c
#include <stdlib.h>
void f(void) {
  // p owns the block
  int *_Owned _Nullable p = malloc(sizeof(int));
  free(p);  // freed exactly once
}
```

<a id="c-9"></a>

### 9. Checked code shall not break an invariant that unsafe or library code relies on

**Rule:** The fields of a `_Private` struct can be used only by `__unsafe` code, so everything else goes through its functions.

**Example (unsafe):** code outside the API changes `size`. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.Nc3BCsIwDMbxe57iO05BOs9Dn0HwAUbdUlfYWmnSwRTf3a3qLZB_fjEGMYwL2jYHsY7RxZ4hrALxTybRlDtFe0l-tsq42ukxsuBFgA9aoobeDRlTZoSIMYY7J0xWu2FNdWDcsnOcaI6-h6t-6N_ay654cjgX4oRjXderSrS9mKwP1Xb5rRJrTgFl_wE)

```c
// only __unsafe code sets size
struct _Private Samples {
  int size;
};
// size no longer matches the buffer
void f(struct Samples *s) {
  s->size = 1000;
}
```

```text
example.c:7:6: error: 'size' is a field of 'Samples', which is '_Private': its fields are used only inside '__unsafe', by the functions that keep its promises; call them instead [SC0050]
```

**Example (safe):** the change goes through a reviewed function. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.jY_BCsIwDIbvfYocpyDzPhQ8ehv4AKVs2VbYWknaDpS-u-2KHsSDp_CHfF8SduQ7B7IlHZRDuKnlPiPDUwBo44D1AxsRG1HXQBg0rtiDlN6wGhA626MIVvfAhZPdjIoqLta3bM-7TTDaFNxE1o9TqgiX9lrw4Qey3fDlTZ4o_tu44Z9Lc0i2wzk_BCc4NqkRsyx_uShtqmwtFKHzZPJMFC8)

```c
struct _Private Samples {
  int size;
};
// reviewed __unsafe code
void samples_clear(struct Samples *s);
// goes through the API
void f(struct Samples *s) {
  samples_clear(s);
}
```

<a id="c-10"></a>

### 10. A pointer that may be null shall be checked before it is used

**Rule:** A pointer that may be null is annotated `_Nullable`, and must be tested before it is used.

**Example (unsafe):** `p` may be null when it is read. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.VYxBCoAgFET3nmKW5sb23qErhNYPBP2KWRDR3TN3LQaGebzRGhnRXnAEPkIQnis2uSTeK76u5qnN1gVCHnALoFA9CkNlA627hJUKbS28kHhE_4jWszyTX3_SaBp_AQ)

```c
// p may be null
int f(const int *_Nullable p) {
  return *p;  // null dereference
}
```

```text
example.c:3:10: error: dereference of nullable pointer 'const int *__single _Nullable' [SC0023]
```

**Example (safe):** `p` is tested first. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.RYxBCoMwEEX3c4rvqqkIdu8deoUS24QOpGNIxm4kd-8UBXeP_x-PRRHdc5GqYOP-cV9T8nMKyFdsBIwjfNRQoG-uAzK4ykUhptnLEa4zswRdi-A22XZwnydqRP_qx7O478KvPXnKjX4)

```c
int f(const int *_Nullable p) {
  // after this, p isn't null
  if (!p) return 0;
  return *p;
}
```

<a id="c-11"></a>

### 11. Undefined behavior shall not occur

**Why:** Safety depends on knowing for certain what code will do. Undefined behavior is a black box: the standard
lets the compiler do anything once it happens, so nothing about the program can be proven after it.

**Rule:** Code whose behavior is undefined is refused. Where that depends on a value known only when the program runs, the program is stopped there.

**Example (unsafe):** a division by zero. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.09dXKM1LSU3LzEtNUUhKzUgsy8wv4srMK1FI0wCRFZoK1VwKCkWpJaVFeQoVCvoKBtZctVxgFbmJmXkaZfmZKShqwPIA)

```c
// undefined behavior
int f(int x) {
  return x / 0;
}
```

```text
example.c:3:12: error: division by zero is undefined [SC0051]
```

**Example (safe):** `y` is tested first. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.09dXqFTILFbISy1LLVIwUMhILUrlyswrUUjTAJEVOgogqlJToZpLQaEotaS0KA-owdYWqNQeiK0UKhSAJlhz1XKBdeUmZuZplOVnpqBoMADJAwA)

```c
// y is never 0 here
int f(int x, int y) {
  return y == 0 ? 0 : x / y;
}
```

## What is checked at compile time and at run time

| Bug | Safe C | Safe C++ |
|---|---|---|
| Use after free, double free, dangling reference | compile time | compile time |
| Iterator or reference used after the container changes | compile time | compile time |
| Data race | compile time | compile time |
| Null dereference | compile time: a `_Nullable` pointer is checked before use | compile time when the checker can see that a smart pointer or `std::optional` may be empty, otherwise run time |
| Read of uninitialized memory | compile time for a local variable; its unset fields and elements, and other memory, read as zero when built with `safecc` | compile time |
| Out of bounds | run time, or compile time in a `__bounds_proven` function | run time, or compile time in a `__bounds_proven` function; pointer arithmetic and indexing a raw pointer are refused |
| Signed overflow | not an error: it wraps around, and is defined | run time |
| Division by zero, shift too far | run time, or compile time if it's certain | run time, or compile time if it's certain |

A check at run time stops the program before the bad access.

### Bounds checking modes

Everything about bounds, for C and C++, is in [Bounds checking](bounds.md). In short:

| Mode | How | An index it can't prove | Run-time cost |
|---|---|---|---|
| **Check only** | run `safecc` or `safec++` with `-fsyntax-only` in CI, and ship with your normal compiler | is a compile error with `-fsafe-c-bounds=proven`, and is left unchecked with `-fsafe-c-bounds=runtime`. You choose one | none |
| **Default build** | compile with `safecc` or `safec++` | gets a run-time check that stops the program | C: Apple's [`-fbounds-safety`](https://clang.llvm.org/docs/BoundsSafety/BoundsSafety.html), 1% to 49% [in our ports](guide.md#performance). C++: hardened libc++, [0.30% on average at Google](https://security.googleblog.com/2024/11/retrofitting-spatial-safety-to-hundreds.html) ([how that cost came down](https://chandlerc.blog/posts/2024/11/story-time-bounds-checking/)) |
| **Proven** | annotate a function `__bounds_proven` | is a compile error that shows the check to write | no inserted checks |

`-fsafe-c-bounds=proven` makes every function proven, in C and C++. Use it with check only and every index is proven at
compile time, while you still ship with your normal compiler.

`__bounds_proven` covers every index and pointer access in a C function. In C++ it covers `operator[]`, `front`, `back`
and `subspan` on `std::vector`, `std::array`, `std::span`, `std::string` and `std::string_view`.

## Compared with Rust and Carbon

In Rust, while a `&mut` reference is usable, no other usable reference to that memory exists. Safe C, Safe C++ and Carbon
allow several, and refuse a pointer once its memory may have been freed or moved.

| | Rust | Safe C++ | Carbon's strict mode |
|---|---|---|---|
| Two mutable references to one value inside a function | refused | accepted | accepted |
| `f(v[i], v[j])`, where your function `f` takes two mutable references | refused | refused | accepted |
| Reference used after `push_back` | refused | refused | refused |
| What says that `push_back` invalidates references | its `&mut self` parameter | a table in the compiler for the standard library, and API notes for other libraries | `invalidate(...)` in the container's own code |

Carbon's strict mode was [designed but not yet implemented](https://github.com/carbon-language/carbon-lang/discussions/8302)
in December 2026.

`std::swap(v[i], v[j])` is accepted, because swapping an element with itself is harmless.

## Proof

The core rules are proved sound in Lean ([the argument in brief](guide.md#how-borrows-are-checked)):

| | What is proved | Theorem |
|---|---|---|
| **Safe C++** | no use after free or after move, across calls (rules 2 and 3) | [`program_sound`](https://github.com/safe-c-project/safe-c/blob/main/safe-c-lean/SafeCxx/Compose.lean) |
| **Safe C** | bounds, null and initialization | [`safe_c_sound`](https://github.com/safe-c-project/safe-c/blob/main/safe-c-lean/SafeC/Sound.lean) |
| **Safe C** | no use after free, double free or dangling stack access | [`own_sound`](https://github.com/safe-c-project/safe-c/blob/main/safe-c-lean/SafeC/OwnSound.lean) |
| **Safe C** | no data races, for every thread schedule | [`thread_sound`](https://github.com/safe-c-project/safe-c/blob/main/safe-c-lean/SafeC/ThreadSound.lean) |

The proofs cover a model of the rules, not the compiler's code, and assume that the standard library does what its
specification says. Tests and thousands of generated programs, run under ASan, check the rest.
