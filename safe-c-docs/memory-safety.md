# Memory safety rules

The compiler keeps memory safe by enforcing these 11 rules. Each error code traces back to one of them, and the core
rules are [proved sound in Lean](#proof).

Every example links to the playground. If a rule isn't being enforced, please
[file an issue](https://github.com/safe-c-project/safe-c/issues/new).

<!-- generated:safety-rules -->
| Rule | Description | Examples |
|---|---|---|
| **1. Every memory access must be strongly typed** | Memory can't be read as a type it doesn't hold, and calls the checker can't resolve aren't allowed. | [C++](#cxx-1) · [C](#c-1) |
| **2. A call must not be given aliased mutable data** | Two arguments alias when they reach the same memory. That is refused if the call can change it, and so is an argument that aliases anything else the function can reach. Inside a function, aliasing is allowed, and rule 3 catches the bugs. | [C++](#cxx-2) · [C](#c-2) |
| **3. Memory must not be freed, moved or reallocated while a borrow of it is in use** | For example, `push_back` can move a vector's elements, so a reference taken before it can't be used after it. A borrow is a pointer, reference, iterator or view that doesn't own its memory. | [C++](#cxx-3) · [C](#c-3) |
| **4. A borrow must not leave the scope of what it points to** | For example, a function can't return a pointer to its own local. A borrow that a function returns is tied to specific parameters in its signature. | [C++](#cxx-4) · [C](#c-4) |
| **5. Every access must be in bounds** | It is proven when compiled, or checked at run time. | [C++](#cxx-5) · [C](#c-5) |
| **6. Memory must be set before it is read** | This includes moved-from values, construction and static initialization. | [C++](#cxx-6) · [C](#c-6) |
| **7. Threads must share mutable data only through locks or atomics** | Anything else is a data race. | [C++](#cxx-7) · [C](#c-7) |
| **8. Every allocation must have one owner, which frees it exactly once** | Freeing it twice, or with the wrong function, is an error. | [C++](#cxx-8) · [C](#c-8) |
| **9. Checked code must not break what unchecked code relies on** | It can't change the private state of `__unsafe` or library code, or turn off a check. | [C++](#cxx-9) · [C](#c-9) |
| **10. A pointer that may be null must be checked before it is used** | Otherwise the access is refused, or checked at run time. | [C++](#cxx-10) · [C](#c-10) |
| **11. Code that is certain to be undefined must not compile** | For example, dividing by a constant zero, or not returning a value. | [C++](#cxx-11) · [C](#c-11) |
<!-- end generated:safety-rules -->

<a id="cxx"></a>

## Safe C++

<a id="cxx-1"></a>

### 1. Every memory access must be strongly typed

**Rule:** Memory is read only as the type it holds, so a cast that reads it as another type is refused.

**Example (unsafe):** an `int` read as a `float` through a cast. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.NctBCoMwEEbh_ZziX0mSjd2n9Coy1QkEdCqTKQji3UuEbh_fK-uHHe_qLVR1HBEnAeMIE14aWNEzNzBKpwSY-NcUyaSqi-0mPs3c_HkDpFcYjpjpIurrxlVDxPnfHhkX_QA)

```cpp
float bits(int x) {
  // reads an int as a float
  return *reinterpret_cast<float *>(&x);
}
```

```text
example.cpp:3:11: error: reinterpret_cast is not allowed; it reads memory as a type it does not hold, which can forge a pointer [SCX0050]
```

**Example (safe):** the bits are copied into a new `float`. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.NYxNCoMwEIX3c4oH3SQru1bxKiWJKR2wk2KeVBDvLg10_f3c1NKyzRljVE7yXEogorI6NWL3OAToOqTy0VzBV24UaiwIsPxFawRYM7fVUDn3fVQ-UqgcG5zc7gc5RX7Pd1BzHsffvw845QI)

```cpp
#include <bit>
float bits(int x) {
  // copies the bits into a new float
  return std::bit_cast<float>(x);
}
```

<a id="cxx-2"></a>

### 2. A call must not be given aliased mutable data

**Rule:** Two arguments can't overlap if the function can write through either. Inside a function, overlap is fine, and rule 3
catches the bug.

**Example (unsafe): two arguments alias.** `out` and `in` are the same string, so `push_back` may move the buffer the loop is reading: a use after free. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.VY5BCoMwFET3_xSDhZKA1K617VUkxlRD648kP4Ui3r203ehy3jyGOXi2z9w7XJJEz8ON6BV8Dxvmd-tZgkrS1_W_xDFkKWEDJ8GOe9ZYcA8Ryo4mwqLGl4Uspzmnse2MfSirG6xEngWT8aw0FsJuKOG6zaownS10Q0BVoQsywsQhT44lwUSHRNheLZF-cnSSI-Pc0Eof)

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

**Example (safe): const where the function only reads.** `same(s, s)` compiles once both parameters are `const`, and `append` is called with two different strings. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.bZBBboNADEX3c4ovolagorKHkpN0M8OYMmqw0YwJiqLcvaK0URJl6e9n-dm7wN1h9oSPLqkPsje7a5I0Bv7aG3OU4GGnidjnSX1dbx28yqwlOuGkuMsDFzhDZsVbi8ANLsZU1R8pDCc61LB8As-jowjpkQYbycNJjLIkjPYEOVI82OndOJEDkh0pf7LMPlVwq0EknSPDom3hfi0CK0YbOC9wNrgbSWhv6zyzrsuK5oHSR8pTv1FVBfmuoYvAh76nSLw6rVQyuP6vhN7iTEEHiugsY4lB6X_fFANrn2cv_pOzcrs-lUhF0ZiL-QE)

```cpp
void append(std::string &out, const std::string &in) { out += in; }

bool same(const std::string &a, const std::string &b) {
  return a == b;
}

// ok: two different strings
append(s, t);
same(s, s);    // ok: neither can write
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

### 3. Memory must not be freed, moved or reallocated while a borrow of it is in use

**Rule:** Once something may have been freed, moved or reallocated, every reference, pointer, iterator and view into it is dead, and using one is an error.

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

Some container calls end only iterators, because the standard says they move and free no element: inserting into
`std::list`, `std::map`, `std::set` and the unordered containers, pushing at either end of a `std::deque`, and an
unordered `rehash`. A reference, pointer, span or string_view into an element stays valid across them.

<a id="cxx-4"></a>

### 4. A borrow must not leave the scope of what it points to

**Rule:** A reference or view can't outlive what it points to, and a function that returns one says in its signature which parameter it comes from.

**Example (unsafe): returning a borrow of a local.** `before` returns the part of `s` before `sep`, so `before(trimmed, "=")` returns a view of `trimmed`, which is destroyed when `dangles` returns. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.fZBRbsJADET_9xQjkKpEjZL2FxqO0CtUm8SBFYk3sjcgWvXu1UJoKdD-WWN55nnmjutubAgvGsTxemXmV8rbztF-ZUxR4NXDMvtgg_O8QNgQhHTsApzCYnBUE3wLXUJpiKLn7gAlK_WGGrRecqOhWSwurFFR64WS2rMGXGzxoBnuqTSk-DCAUBiFcW2YaJrrWGmQ5CmD5q3jJolH6dJ8mtv8LR3uhXeO6ZRzKce_SszK2dIARYHWMf1qovIifj993orvEY1-aKdvo5hFtz-gGsvrjvR_sKKARedr2-G0vIIN4vqeGpRHhnMpz-nETiJe7sIfuafrG_RJz2ILJ3rHAb11nNz2ZWNb23I3y1DFEXGO-ZNnLN-mubp3SlI8fv9dnbUY8AU)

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

**Example (unsafe): a view of a temporary.** The temporary string is destroyed at the end of the line, so `t` points at freed memory when it is used. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.ZY7BisJQDEX3-YpLRXgPRMetVb9EkOrL2ICNkqSKiv_uQkcGuj1wz7kj0f2xL4zl3qPIaU2jL_Ew0cOQbC_C1zWRR1ks_iGESZcG1DMeMI7eFD71fudhaZ5rPIlEA10jmjIeBMxmiJYR3J1P1tgNrMXRsjEBwxxWg2SqgFaqnOuPDqXRw5H9T3A20fhN1fjeb7SaIKYud07vweflT01PegE)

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

**Example (unsafe): pointer field.** `last` can outlive the string it points to, and nothing at a later `*last` shows it. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.LcwxDsIwDAXQ3af4EguwlLkBFk4SpVFiyTgodqhQ1bszwP70DqxJxpJxNe-s5U40TdDmlbXA4sdQ2wppWnCWaA7hdzYy7yM5HjHVjA2pqTnMl3n-PX98gw6Rl_eAPRCxOp6R9XjChp59dMUlYKcv)

```cpp
// nothing says how long *last lives
struct Cache { const std::string *last = nullptr; };
```

```text
example.cpp:4:35: error: field 'last' borrows memory the struct doesn't own; Safe C++ needs to know how long it lives [SCX0014]
    3 | struct Cache { const std::string *last = nullptr; };
      |                                   ^
example.cpp:4:35: note: keep the borrow as a reference: declare 'last' as [[clang::lifetime(src)]] const std::string &, mark 'Cache' [[clang::lifetime_params(src)]], and give it a constructor that takes what it borrows
example.cpp:4:35: note: or store an owning type: std::string, std::vector, std::unique_ptr
example.cpp:4:35: note: or store an index into the container it points into
```

**Example (safe): a view used while its string lives.** The result of `first_word` borrows from `s` and is used while `s` is alive. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.ZY_dagIxEIXv8xSHldYsyK7X_j1FLwXRTbYOxKTMTAwoffdixSWll3NmvsM3M4pDyM5jM4g6SjszmxJRpvj5PzlcyZedMX2Pj7MHe8lBcUrMqQhGThdIZ0TdalUBGIlFDyWxs0OKoqgu8C4t7gZgr5ljvfqFrbSd5JMo2-UC0o0UnZ1j3rZr820MRcXlSNE-S-piwbaebXP2ISSUxME17doAfT-5y1_46V2wrd3lBQlEKQQcA139C_xiijra5u2W97FZoHRCN28fntNzy4fzDw)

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

If the body is in another file, or a class holds borrows, you may need to
[write the lifetimes yourself](safe-cxx-details.md#writing-lifetimes-yourself).

<a id="cxx-5"></a>

### 5. Every access must be in bounds

**Rule:** Every index is proven in bounds at compile time (in a `__bounds_proven` function) or checked at run time by hardened libc++; indexing a raw pointer is refused. If you build with another compiler, only the proven ones are safe.

**Example (unsafe):** a raw pointer doesn't know how many elements it has. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.NY7BDoIwEAXv-xUvMVHwIMYjID9iPNR2Yxtx25QFD4R_N0I8T2YyuyC2Hx2jndhqzB0FUagP2RU2yqAY1NX1Btsg2mE_lZgJqCoYZPNBikGUM7wZIBE9y1M9AZv_6x0TrphOzqgpyoaAzDpmQbpd7s1askYOigfDerYvdrTQevI2QYoS8984N1joCw)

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

**Example (safe):** `v[2]` is checked at run time, and stops the program if `v` has fewer than three elements. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.NcxBCsIwEEbh_ZziB0GSjS0u29KLSBchGeygTiGZZmHp3cWK6-_xTqLxuSbGUDnakkcSNdgsObm4aDEUS133w0HURpyrx0ZA0yDOHB-cEO5Bvm29FHmz8wRktjUr6u069bTTsX0FUeex_bHtsdMH)

```cpp
#include <vector>
int third(const std::vector<int> &v) {
  // checked against v.size()
  return v[2];
}
```

**Example (unsafe):** with `__bounds_proven`, an index the compiler can't prove is an error. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.PY1BDoIwEEX3c4qfsIFExTUQLmIMqW2FiTIldOpCwt0NGN2-__NexmKfyXk0Nqpz_t5S9kdxMtJSWUIC5iRH5dHDDt4-IligA0fck1jlINR1t5DExW6aw8sLsSh6r3lUV1WbqbFBooJFW5gDvpzfvlNwgYWAvaQDS49dEsFoYE7bKy8ImL2mWWAufK1ppb0xGpa8wPIbzzVW-gA)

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

**Example (safe):** the check comes first. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.RY7BCoMwEETv-xUDvSiU2rNaf6QUiSaWhbgRs7ZQ8d-LSu31vZlhTiytn6xD2Ua11nUVnQ4UByMV1XUTJrGxHsbwckIsiqfTJKrN8zVStkGigkUrmDN2zh9XKzjFTECWYStHMEqYy2qTFI3z4U0Ad0gY1e0wKUan0yi4Fnu7Df3A3kVogMHgDQt8MJbwS5o7PwpaaLvXG5YkxfyfwUJf)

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

### 6. Memory must be set before it is read

**Rule:** A variable can't be read before it has a value, or after it was moved from.

**Example (unsafe):** `s` is set on one path only. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.NY0xCsMwEAT7e8WUUmWllp2_uFBiQXIy1pkoGP89KOBuF2Z2sxo1P9VlNZrnEOixRhgGtBg1mfxLTUZRiibW2RaKvr4df-Aad4KnMnGLAluyfdNrZdeufpakNMaJIKdIf3nPWZ3nuPgQOeUH)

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
```

**Example (safe):** `s` is set on every path. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.NYwxCoQwEAD7fcWUSWWsg_7FImoKV0nWw0P8-5EDu4EZJqtR86Iuq3F5boGGlYEQoeuoydiV9EnlyzHZ2pIZdzES_L_so0BJdhalRnlE2mObsjrP_ZoQeeQH)

```cpp
int sign(int x) {
  int s = 0;  // set on every path
  if (x > 0) s = 1;
  return s;
}
```

<a id="cxx-7"></a>

### 7. Threads must share mutable data only through locks or atomics

**Rule:** Two threads can use the same data only if it is read-only, atomic or guarded by a lock.

**Example (unsafe):** two threads change `hits` at the same time. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.NY5BCsIwEEX3c4oPgrR00a4b9SLiIiSRjNgEJhO7KL27xOLyLd77_8TJvasPuGiUYP2NPpk9XK5Jux4bAZwUkbXgiskQMI5YhTUUPCUvsClrDILDJ6Con-fXgdDufm7yA9svMgwGe98yf2o9sS4UrKwRSjtRm1wsp_YAErRKwmSw0xc)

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

**Example (safe):** each change is one atomic step. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.JYpNCoAgEEb3c4oP2hQuam3SXUKFBmoMHdtEd49y-X46Fr_XEOFWTQf7hYoGaxs4Fl2wsZaZxhFJIlpA0XjSlTjApyraD7j_z5gZDxGL4lhZfp-j1iyYvvIC)

```cpp
#include <atomic>
std::atomic<int> hits;
// one atomic step
void count() { hits++; }
```

<a id="cxx-8"></a>

### 8. Every allocation must have one owner, which frees it exactly once

**Rule:** Every allocation has one owner, which frees it exactly once, so `new` and `delete` by hand are refused.

**Example (unsafe):** nothing says who deletes `p`. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.LY1BCsIwEADv-4o5tiJUz8HHlGa1gbopSdogpX-XoMc5zMweg-fZ9RwCw4DFMgd7kcdPps4Rr4sWzYQiEKxwWXlgWht09979vCluiydtRqlh0isxYbprEv4JVienSEu8x2BtSdKyJePmOOUL)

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

**Example (safe):** `p` deletes it, once, when it ends. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.FcxBDoJADAXQfU_xEzewQraAXMVMbI2NTAeHVmMIdze-A7yT2m0JFkxZcqnfmd5FGfemxU5A14FlERfG5yGGFWK8EZDCC1ZcsDkPQ05PuYbpK2RS87np25EOIjVHTmr_DVU8quE84qAf)

```cpp
#include <memory>
void f() {
  // deleted when p ends
  auto p = std::make_unique<int>(1);
}
```

<a id="cxx-9"></a>

### 9. Checked code must not break what unchecked code relies on

**Rule:** Data that `__unsafe` or library code relies on can be changed only through that code's own functions.

**Example (unsafe):** `Samples::get` is `__unsafe` and trusts `size`. If any code could change `size`, `get` could read out of bounds. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.XY7BDoIwEETv_Yo5CSTG1ivEr_ADSCkFm8DWsK1GCf9ugOrB02Z33s6MGTQz6joS687iqsf7YBmzuMdmcKYUgJTYlyPYQ9PLk4XRBHPT1Fu4IABHAezeFheoan8KU-TAyNZzlpDehnydroDxxKESSyWkBPnnphWYrG4ZPgb4Do2P1LJ4eNeiy7_lDlxgBp9S3lkpVWERYjVOTFn-J2HGZEOcCO4Hj9pRvnolZbP5AA)

```cpp
class __unsafe Samples {
public:
  // public, so anyone can change it
  int size = 0;
  // trusts 'size'
  int get(int i) const;
};
// now get() reads out of bounds
void f(Samples &s) { s.size = 1000; }
```

```text
example.cpp:9:24: error: a field of an __unsafe class reached from outside the class is not allowed; its unchecked code relies on its fields changing only through its methods [SCX0090]
```

**Example (safe):** `size` is private, so only the class can change it. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.XY6xDoJAEET7_YqpDDRiDbGwtDPxA8h5LnAR7sjtHYWEfzeHSGG1xduZN7pXIqjraEU1jLsaxp4FM43x0RtdElAUeDGPAjFvhnbesw4ETM48oXtWPssxf-kZpwoLAcYGtByydE0O7ayEikZvJhU4tSawR2ipqCjQOhaEzrvYdggd43K70qppst-yg6yy4yZONkpdGy_LfytmeA7RW5j9eVDGrqM3so7-AA)

```cpp
class __unsafe Samples {
public:
  // keeps size correct
  void clear() { size = 0; }
  int get(int i) const;
private:
  int size = 0;
};
// goes through the API
void f(Samples &s) { s.clear(); }
```

<a id="cxx-10"></a>

### 10. A pointer that may be null must be checked before it is used

**Rule:** A pointer that may be null is tested before it is used; where the compiler can't tell, the program stops instead of using it.

**Example (unsafe):** `p` is empty, so `*p` reads through null. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.NcxBCsJADEbhfU7xgxsVoa47pVcR6aQQmEnHNFkU6d2lBfffexfRqURmDJXrYttIoo75esOXgK4D1-bbA-sCjVIIWD33fah8gl_NbRD1ES0RYOxhintLZ3l4ZDae2Vgnpp3OeX2LHv-_fybs9AM)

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

**Example (safe):** `p` is tested first. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.Rc1BCoMwEEbh_ZziL0KbSMGuVbxKEU3oQDKmyWQh4t0LhdLdW3zwGpYl1NVhjC5ueZ-IReHNsklRFF37vgq_q3smzSOLTrgmi4OArsPs1WXoi8sdCVzkppAaAgHsYS7JIjutWfAYCL9u00AnfUdxZjEWx5_hpA8)

```cpp
#include <memory>
int f(const std::unique_ptr<int> &p) {
  // after this, p isn't null
  if (!p) return 0;
  return *p;
}
```

<a id="cxx-11"></a>

### 11. Code that is certain to be undefined must not compile

**Rule:** Code that is certain to be undefined is an error, and overflow, division by zero and a shift that is too far stop the program when it runs.

**Example (unsafe):** a division by zero. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.09dXKM1LSU3LzEtNUUhKzUgsy8wv4srMK1FI0wCRFZoK1QpFqSWlRXkKFQr6CgbWCrVcYPncxMw8DSRZsAwA)

```cpp
// undefined behavior
int f(int x) { return x / 0; }
```

```text
example.cpp:2:25: error: division by zero is undefined [SCX0226]
```

**Example (safe):** `y` is tested first. [Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.TYsxCoAwEAT7vGJKBSFXK8G3WJyYwhRnlATx7xIrm51iZr2nEg-SXmoIm5q6mDJr17YMNNSeG9N8WqISAsKMMFLw1InHfZ99ian7pdLMCw)

```cpp
// y is never 0 here
int f(int x, int y) { return y == 0 ? 0 : x / y; }
```

<a id="c"></a>

## Safe C

In Safe C an owner is an `_Owned` pointer, and every other pointer is a borrow.

<a id="c-1"></a>

### 1. Every memory access must be strongly typed

**Rule:** Memory is read only as the type it holds, so a pointer can't be converted to a pointer to an unrelated type.

**Example (unsafe):** a pointer to a struct turned into a pointer to another type. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TY7LCsIwEEX3-Yq76wOhLko3wV_oL0hiRg20E8lMfFD671IK4vLCPZwjmstFMaZAWBBZ0Z7HMk3OTwSmt1qs1jxTDLjW8nduucFigK6D3gniZoL_KMkBTuDAZfaUDTAlvqH1UQUn1Ptq2O4opxeqTVPhkSKrwClcCJlEMPQGP3LorVmN2QpnF7nekhosyKQlM44Wq_kC)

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

**Example (safe):** copy the bytes instead of casting the pointer. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.NY3BCoMwEAXv-xUPCpKA1N4t_ReNm7qgG0nWoi3-e5HS6wzMXETDtA6Me7Es-ryOD4pT6gy9WHGihs3jQ8CPxpaApkFIi3CBjYx-Ny41NGFJosYZoStGwMxzWHZXxRrVVqPIm1N00fuzkdnWrGfvIDo3cyfqXkkGj8_f3loc9AU)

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

### 2. A call must not be given aliased mutable data

**Rule:** Two arguments can't overlap if the function can change what one of them owns. Inside a function, overlap is fine, and rule 3 catches the bug.

**Example (unsafe):** `grow` may free `b->data` while it still has `x`, which points to the same memory. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.lY1BDsIgFET3PcUsS1ODa0lceAA9QgOWGpIWDAWLIb27AarRpbufmXnvU4rusmjZH3DyAwYr5YyeO17Nzvqry2mE0g5NGaI7-3HkYpR5x7CyilJM_JlpiN0x8w-jetysWeovUyPazfWRBJL5gLtR2s2pNhAFH35ZgliMon2_IQxr9ccvRNRpTQTbjpANaThxpUuGCCudtxr71L4A)

```c
// _Owned: Buf frees data
struct Buf { int *_Owned _Nullable data; };
// may free b->data
void grow(struct Buf *b, int *_Nullable x);
// x points into b
void f(struct Buf *b) { grow(b, b->data); }
```

```text
example.c:6:25: error: two arguments of 'grow' reach the same owner and it may change one; make that parameter 'const', or pass a copy [SC0016]
```

**Example (safe):** pass the value. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.hY5BDoIwEEX3nOLvBKKBtU008QB6BDKlRRtrMTAFDOHupoAxrtz9zJv3Z1pufMk4-QojjGOkxaV3WqE4e2tJWg1FTAKTiLIMTHfdglDWzxfqCnzTwYq62ihcm7qP229hKrdz5ZDMbsAoyW0YxnVkjSLWMKtc_ZoJxqVPbiF3h_ADjkg_cY88EZiif4cxIg4riRRrGGYt0AcZt8wwotHsG4c80Dc)

```c
struct Buf { int *_Owned _Nullable data; };
// takes a copy of the int
void grow(struct Buf *b, int x);
// grow can't invalidate it
void f(struct Buf *b) { grow(b, b->data ? *b->data : 0); }
```

<a id="c-3"></a>

### 3. Memory must not be freed, moved or reallocated while a borrow of it is in use

**Rule:** Once memory may have been freed, moved or reallocated, every pointer into it is dead, and using one is an error.

**Example (unsafe):** `p` is read after the `free`. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TY7LDoIwFET3_YpJ3ACJ4lp8JH6AbtyTll5iYy2kvdUF4d-NBYzbmTknszKusVET9oG1NWpzP4qyRH19O9I7nGOL1hMFaMlSBPax4ZQOMI5RTEPUl2itVJbSrsJYiW_dZn9EoXIMAihL9FCd99171mJ2_SQ9DlDrY3JNxHTCMKTTCMRh6cEdXLRWIG2y-iYflM1lnn9xTxy9Q48Tih47bKukjIEgWyafQDGKdPkpjctendE5hoXcVhjFBw)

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

**Example (safe):** read it before the `free`. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TY5BTsMwEEX3PsWXWDSJKOm6oUXiALBhH9nxWB3VOJE9LkJR7o7iBsR25r2n_8Bh8NkSnpNYz-bpclZti_79K5A94jU7uEiUYLVolSTmQcp1BgdBcwfRv2XvtfFUuA5Lp9a3q_4ZjakxK2zenzDhBLM_F08BbYtI2sKQGyNBLlQGbJ7jmAQnTHhBM-GIw-qsQNV_6CtVW6mut5bGME7fj0gjWHYJSdh73LRnq4BIkmO4Vzu1qDL6U3OobiPbGvMvceiwqB8)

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

### 4. A borrow must not leave the scope of what it points to

**Rule:** A pointer can't outlive what it points to: not a returned address of a local, and not a pointer kept after its owner is gone.

**Example (unsafe):** a pointer to a local, which ends when the function returns. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.NY1BCsIwEADv-4o5SRWh9Rx8TDCrDepGklUC0r-LhV5nYCabc7gOn5LTnq9ANqdz5hRgHCmGz0rzeLnLSjpqqTFr1SOtrPpVsrlWUrTbQ5tAVX9XY9eDLCL_6DNm2z6bngKL_AA)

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

**Example (safe):** the value is returned, not its address. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.y8wrUUjTKMvPTNFUqOZSUMjMK1GoULBVMLTmUlAoSi0pLcpTqLBWUNDXh_KKFRIVkvMLKrlqubhAinMTM_Ng-mEaDKwVarkA)

```c
int f(void) {
  int x = 1;
  return x;  // returns a copy
}
```

A borrow that crosses a call can be described with `_Noescape`, `_Until_next_call`, `_In_pool` or `_In_pool_of`.

<a id="c-5"></a>

### 5. Every access must be in bounds

**Rule:** Every access is proven in bounds at compile time (in a `__bounds_proven` function) or checked at run time against the pointer's bounds; a pointer parameter or field with no count points to one object. If you build with another compiler, only the proven ones are safe. [How bounds checks work](bounds.md).

**Example (unsafe):** `p` points to one `int`, and the code reads the third. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.NcsxDsIwDEDR3af4Y9sliLVHQR2gKcIDdpQ4LFXvXoHE-qSXEoXiatEIx21DLUQtiJfWPKxuLb7GVEZ2gbpFr0a5XZcZUsJ74E8e3i03OeS333e14eOaR_Z_ucwccgI)

```c
// p points to one int
int third(const int *p) {
  return p[2];  // out of bounds
}
```

```text
example.c:3:11: error: array subscript on single pointer 'p' must use a constant index of 0 to be in bounds
```

**Example (safe):** `__counted_by(n)` says how many elements there are, and `p[2]` is checked against it at run time. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.NY1BCsMgEEX3c4q_1FKwdJujlCJWpRlKRjFjIYTcvRjo7vF4n-8cKmph0RVaIBhELAqduSUTi6w6JC7ex9JFc_KvzYhFvZ5eLHYCnEOcc_zkhPAOPFaCoGhdoLxkAlrW3gT1cX9OdND5sgQW8y2cLPZ_cJtw0A8)

```c
// p points to n ints
int third(const int *__counted_by(n) p, int n) {
  // checked against n at run time
  return p[2];
}
```

**Example (unsafe):** with `__bounds_proven`, an index the compiler can't prove is an error. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.NY1BCoMwFET3OcUstbTYvb1JKUFjqp_i_JL8CEW8e9HS1TADb17TgIpUeDGZI8IUwytDCJsk41kYTJTO-14Lh-zfSZdIJzSM0aqgzIa9nbwPWmhx8P2nYo3ufOz8hdRYHZCilUR0d3m0QLPLbRKOOH4zBDfQbe4QzJ2wWlSGGuufvLbY3Bc)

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

**Example (safe):** the check comes first. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.RY5BCoMwFET3OcUsk1LQvdqLlBKiScuH-L-YaCnq3YtK6WqYYeYx1rYysU92GGUOrIgzXiHrTjhl7O5ibScT5-Bt-9Fs4K5HzqeQwaKAosBBSChRNyDUYLQhylsB9ITekxLrCsKtARuMIU8jo6zOdSf9QDEkZIHDEB0xojiv8Gu6Oz0qtanjY--I9SzkDZY_Cpv6Ag)

```c
__bounds_proven
int get(const int *__counted_by(n) a, int n, int i) {
  // proves 0 <= i < n below
  if (i < 0 || i >= n) return 0;
  // compiles to a plain load
  return a[i];
}
```

<a id="c-6"></a>

### 6. Memory must be set before it is read

**Rule:** A variable can't be read before every path has given it a value.

**Example (unsafe):** `s` is set on one path only. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.NY1BCsIwFET3_xRvmawa17HepWC0Af2R5lcjpXeXCN3Ng3kzWY2a7-qyGs2zCfRYIwwDWoyaTP5Qk1GUoonXZDNFH99ev-EaF4KnMnKKAkuyddFjZdWufuakNM4jQXaR_vKcsrp3yVfPdjghsssP)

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
```

**Example (safe):** `s` is set on every path. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.NYwxCsMwEMD2e4VGe4o7m_YvgTjtDb0U-xISQv5eXOgmkJCa0_RpQc3ZI6dAx8adlGEYaMVZjLKVevAZ_dWTmbDzIMVfecsCtfhajZblEumP96gWtkWnyPm3KXPJFw)

```c
int sign(int x) {
  int s = 0;  // set on every path
  if (x > 0) s = 1;
  return s;
}
```

<a id="c-7"></a>

### 7. Threads must share mutable data only through locks or atomics

**Rule:** Two threads can use the same data only if it is `const`, `_Atomic` or guarded by a lock.

**Example (unsafe):** two threads can change `hits` at the same time. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.PcsxCsMwDEbhXaf4x4YM7p7TKLbAGiqDrCSEkLsHl9LtwcdLCb2yS8F6QnbxE1FduFAPDs1QC1SNvlBKiKP9uCOzwTkL7U0LctssXiMnXN9hnhfcROP_sNrfXGJzw3voAw)

```c
// shared by every thread
static int hits;
// two threads can race
void count(void) { hits++; }
```

```text
example.c:2:12: error: 'hits' can be changed by any thread, so two threads could race on it; declare it '_Thread_local' (one per thread, the same as now in a program with one thread), '_Atomic', '_Guarded_by(lock)', 'const' if it never changes, or mark it '__unsafe' if one thread sets it before the others start [SC0024]
```

**Example (safe):** each change is one atomic step. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.PYtBCoMwFET3_xQDbiyCulcKPUkJScAP-lPMpBvx7iUK3Q3vvWnU_FpCxJwZHNOmvl-ekumoHu_XRaBGLMo8yTAgWcRdIjN-5Js0wKdibOt84LjarptwitTr5tT-bo8su2Gs9gc)

```c
#include <stdatomic.h>
static _Atomic int hits;
// one atomic step
void count(void) { hits++; }
```

<a id="c-8"></a>

### 8. Every allocation must have one owner, which frees it exactly once

**Rule:** Every allocation has one owner, an `_Owned` pointer, which frees it exactly once or gives it away.

**Example (unsafe):** `p` ends and nothing frees its block. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.Nc0xDoJAEEbhfk_xJzZgIdaiHkGPQBZ2CBOGWcLOSqLh7oZEq9d978DaSQ6Ea7Ig3J6Gu3tFDuiLPSU-DqgqzIirJthAaCV2owNYDcfmuSoFNI8s4lshzLhh8iKxKxK_KfYFq5Vl7bafQxoSVrYhZoNHvxBd4CHkR-d2c_Ks_zkWsrwozjU29wU)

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

**Example (safe):** `p` is freed once. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.NY3NDoIwEAbv-xRf4qX1IN5RH0EfgZR2CY3LltAi_oR3N5h4msxlZhfVyxwYp1yCxPbQX-iRYkBnNlh8CKgqjEiLZpSe0UrydwKiFuyb26Ic0FxnEdcKY8QZgxNJ3uT45tSZqMXamoBuYjajrX_BTQL46XyRF5J6ppVoaw4u6n-Oics8KY41VvoC)

```c
#include <stdlib.h>
void f(void) {
  // p owns the block
  int *_Owned _Nullable p = malloc(sizeof(int));
  free(p);  // freed exactly once
}
```

<a id="c-9"></a>

### 9. Checked code must not break what unchecked code relies on

**Rule:** The fields of a `_Private` struct can be used only by `__unsafe` code, so everything else goes through its functions.

**Example (unsafe):** code outside the API changes `size`. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.NY1BCsIwFET3OcUsqyCJ66JnEDxAie2PDbQ_kv9T0NK7S4PuBubNG2uReHqj6wqLD4Q-DQQhFUj8kBHNpVd0txwXr4S7n18TCVZE1oq02Fpjbc3ghCnxkzJmr_1IAh0JjxICZbOkOCA0P-XfdJQDVsjpWgUXnJ1zLTZj9oPZR2723c5k0pIZtf0C)

```c
// only __unsafe code sets size
struct _Private Samples { int size; };
// size no longer matches the buffer
void f(struct Samples *s) { s->size = 1000; }
```

```text
example.c:4:32: error: 'size' is a field of 'Samples', which is '_Private': its fields are used only inside '__unsafe', by the functions that keep its promises; call them instead [SC0050]
```

**Example (safe):** the change goes through a reviewed function. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.jc9BCoMwEAXQfU7xl1oodh9a6LI7oQcIQUcNaFIyiUKDdy9RSqF00fXMfzOfg49NgKq9mXUg3PX0GImRYGwAmydJrFJUFTzNhhZqoVS0rDtC41oSszMteE-pZiTtC97NN3XgcgN6R4wweBf7AWEgXOvbHu9-RJC-1VJiFf_dQ_p8mcDHSy6CM04Sa0Zyt0kbW2Qtb3sK0dttLl4)

```c
struct _Private Samples { int size; };
// reviewed __unsafe code
void samples_clear(struct Samples *s);
// goes through the API
void f(struct Samples *s) { samples_clear(s); }
```

<a id="c-10"></a>

### 10. A pointer that may be null must be checked before it is used

**Rule:** A pointer that may be null is annotated `_Nullable`, and must be tested before it is used.

**Example (unsafe):** `p` may be null when it is read. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.NcxBCoAgEEbh_ZziX1Yb23uHrhCWIwjTJKZBRHePhHZv8z1jkLC5CwtDqwhFLQjduutR8PUwT1XELcJIPW4CMpeaFUOygDFNwXPmwJl1ZXqoTTYXtTv36HvcvxktHnoB)

```c
// p may be null
int f(const int *_Nullable p) {
  return *p;  // null dereference
}
```

```text
example.c:3:10: error: dereference of nullable pointer 'const int *__single _Nullable' [SC0023]
```

**Example (safe):** `p` is tested first. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.RcxBCsIwEEDR_ZziuzIpQt33Dl5BoqY4EKchnbgpvbu4EHd_8fhqzhzui62OmjNcL72UdCuZGtkExpE0e274U9cTFV3t6FgvRUBnwqFGWvbejPMk_Hqok-wi3-srqYX3oo_I9qfs8gE)

```c
int f(const int *_Nullable p) {
  // after this, p isn't null
  if (!p) return 0;
  return *p;
}
```

<a id="c-11"></a>

### 11. Code that is certain to be undefined must not compile

**Rule:** Code that is certain to be undefined is an error, division by zero and a shift that is too far stop the program when it runs, and signed overflow wraps around.

**Example (unsafe):** a division by zero. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.09dXKM1LSU3LzEtNUUhKzUgsy8wv4srMK1FI0wCRFZoK1QpFqSWlRXkKFQr6CgbWCrVcYPncxMw8jbL8zBQkFWBZAA)

```c
// undefined behavior
int f(int x) { return x / 0; }
```

```text
example.c:2:25: error: division by zero is undefined [SC0051]
```

**Example (safe):** `y` is tested first. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TYuxCoAgGAZ3n-JGg0DnQnqWoD9yyMBMlOjdw6aW74a7zxgq_iRIlohlkyjKh8Sq25aehtpxEyVdMVBxDsuEZaBgqCOP-j777IPOh19-uW32BQ)

```c
// y is never 0 here
int f(int x, int y) { return y == 0 ? 0 : x / y; }
```

## What is checked at compile time and at run time

| Bug | Safe C | Safe C++ |
|---|---|---|
| Use after free, double free, dangling reference | compile time | compile time |
| Iterator or reference used after the container changes | compile time | compile time |
| Data race | compile time | compile time |
| Null dereference | compile time: a `_Nullable` pointer is checked before use | compile time when the checker can see that a smart pointer or `std::optional` may be empty, otherwise run time |
| Read of uninitialized memory | compile time for a local variable; other unset memory reads as zero when built with `safecc` | compile time |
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

The core rules are proved sound in Lean:

| | What is proved | Theorem |
|---|---|---|
| **Safe C++** | no use after free or after move, across calls (rules 2 and 3) | [`program_sound`](https://github.com/safe-c-project/safe-c/blob/main/safe-c-lean/SafeCxx/Compose.lean) |
| **Safe C** | bounds, null and initialization | [`safe_c_sound`](https://github.com/safe-c-project/safe-c/blob/main/safe-c-lean/SafeC/Sound.lean) |
| **Safe C** | no use after free, double free or dangling stack access | [`own_sound`](https://github.com/safe-c-project/safe-c/blob/main/safe-c-lean/SafeC/OwnSound.lean) |
| **Safe C** | no data races, for every thread schedule | [`thread_sound`](https://github.com/safe-c-project/safe-c/blob/main/safe-c-lean/SafeC/ThreadSound.lean) |

The proofs cover a model of the rules, not the compiler's code, and assume that the standard library does what its
specification says. Tests and thousands of generated programs, run under ASan, check the rest.
