# Adopting Safe C++

> This page is for C++. For C see [Adopting Safe C](adoption.md).

[Back to the README](../README.md)

| | |
|---|---|
| Opt a file in | build it with `safec++` (`clang++ -fsafe-cxx`) |
| Check only, keep your compiler | `safec++ -fsyntax-only file.cpp` in CI |
| Opt out a block or function | `__unsafe { }`, or `__unsafe` on the function |
| Opt out a header not ported yet | mark its functions `__unsafe`, or call it only from files built without `-fsafe-cxx` |
| Link with other files | same ABI, when both sides use the same libc++ settings ([details](safe-cxx.md#abi)) |
| Decide you don't like it | drop the flag; the file is standard C++, and other compilers ignore the attributes |

Run-time bounds checks come from hardened libc++, so build with libc++.

## Most common rewrites

Most of a port is replacing a raw pointer with something that knows its size or its owner. In the re2, leveldb and
yaml-cpp ports, these are the changes that show up most (net lines added, from the ports' diffs):

| Rewrite | Net lines | Before | After |
|---|---|---|---|
| An index instead of a pointer that walks a buffer | +185 | `for (const char *p = s.data(); p != s.data() + s.size(); ++p)` | `for (size_t i = 0; i < s.size(); ++i)`, then `s[i]` |
| `std::span` instead of a pointer and a length | +184 | `int sum(const int *p, size_t n)` | `int sum(std::span<const int> v)` |
| `std::string_view` instead of `const char *` and a length | +172 | `bool starts(const char *s, size_t n, const char *prefix, size_t m)` | `bool starts(std::string_view s, std::string_view prefix)` |
| `std::vector` or `std::array` instead of a C array or `new T[n]` | +144 | `int buf[16];` then `buf[i]`, `new int[n]` | `std::array<int, 16> buf;`, `std::vector<int>(n)` |
| `std::unique_ptr` instead of `new` and `delete` | +101 | `Node *make() { return new Node; }` | `std::unique_ptr<Node> make() { return std::make_unique<Node>(); }` |
| `std::optional` instead of a null pointer meaning "no value" | +45 | `const Entry *find(int key)` | `std::optional<Entry> find(int key)` |

Safe C++ refuses the before column where it indexes or walks a raw pointer, or calls `new`, with errors like "pointer
arithmetic is not allowed in Safe C++; use std::span, a container or an index" and "'new' is not allowed in Safe C++;
use std::make_unique, std::make_shared or a container". The last row is the exception: a pointer you check for null
first is accepted, and the ports moved to `std::optional` because it says "maybe no value" in the type.

An index is also how objects point at each other: a field `uint32_t parent` (a position in a vector) instead of
`Node *parent`, which can't dangle when the vector grows.

The counts are grep matches over each port's diff, comments included, so treat them as rough.

## Lifetimes

Most lifetimes are never written, like Rust's elided ones: a function's result borrows from its
parameters, and a method's from its object.

```cpp
std::string_view first_word(const std::string& s);

std::string_view w = first_word(std::string("hello world"));
// error: temporary object does not live long enough
```

**Structs that hold references.** Most of the time you don't write lifetimes. If a function takes a
`std::string` and returns a `std::string_view`, the compiler assumes the view points into that string.

That breaks down when a struct holds views. Here `Entry` holds two `string_view`s, and `make` fills them from
two different strings. Nothing in plain C++ says which string each view points into, so the compiler can't
tell when one of them dangles. You write it down:

```cpp
// Entry holds two views, and each one can point into a different object.
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
};

// k points into a, v points into b.
[[clang::lifetimes(key = a, val = b)]]
Entry make(const std::string& a, const std::string& b);
```

Now the compiler tracks each view on its own:

```cpp
std::string_view g(const std::string& name) {
  Entry e;
  {
    std::string value = "42";
    e = make(name, value);
  }             // value is destroyed here
  return e.k;   // fine: k points into name
  return e.v;   // error: v pointed into value
}
```

It's the same idea as `struct Entry<'key, 'val>` in Rust. The compiler also checks that the body of `make`
really does what its annotation says.

If your class only holds one view, `[[gsl::Pointer]]` is enough. `std::vector`, `std::optional`,
`std::array`, `std::deque` and `std::span` of these classes are checked too. Not supported yet: maps and
sets of views, containers of containers of views, and saying one lifetime outlives another.
