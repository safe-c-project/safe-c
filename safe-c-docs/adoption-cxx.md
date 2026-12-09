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
