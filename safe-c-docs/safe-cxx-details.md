# Safe C++ in detail

[Back to the memory safety rules](memory-safety.md)

## How callers are checked

A callee may assume that a mutable borrow it is given doesn't overlap any of its other arguments. Every caller is
checked so that this holds:

1. Every borrow records what it may point into: `s`, some element of `v`, the children of some element of `n.kids`.
2. At a call, the arguments are compared in pairs. If the compiler can't tell whether two of them point into the
   same memory, it assumes they do.
3. If an argument the callee can write through may overlap another argument, the call is refused (SCX0001). Only
   the signature counts: the body may be in another file, behind a virtual call, or changed later.
4. The library calls your functions too, like `std::equal` calling `compare`. Those calls aren't in your code, so
   a function with mutable reference parameters can't be handed to a library function that may pass it the same object
   twice (SCX0031).
5. Any way a borrow could reach a function without going through a checked call is refused: a borrow kept in a
   class field, a mutable global, a write through `shared_ptr`, or a call through a function pointer that passes a
   borrow.

So two mutable borrows of the same memory can't reach one function: every path goes through a check or doesn't
compile. [Proof](memory-safety.md#proof) shows the rules are sound across calls at any depth.

## Views that overlap inside a container

**One argument aliases itself.** `walk` gets one argument, so no check between arguments sees `reserve` free the buffer `views[1]` points into. Safe C++ refuses the overlap where the second view enters the container.

```cpp
struct Node { std::vector<Node> children; int value = 42; };

void walk(std::span<std::span<Node>> views) {
  // may free what views[1] points into
  views[0][0].children.reserve(100);
  // use after free
  std::printf("%d\n", views[1][0].value);
}

std::vector<Node> roots(1);
roots[0].children.resize(1);
std::vector<std::span<Node>> views;
views.push_back(std::span<Node>(roots));
views.push_back(std::span<Node>(roots[0].children));
walk(views);
```

```text
example.cpp:20:19: error: this view overlaps one already in the container; a function given the container could write through one while it reads the other [SCX0011]
   18 |   views.push_back(std::span<Node>(roots[0].children));
      |                   ^
example.cpp:20:19: note: keep views that overlap in separate containers
example.cpp:20:19: note: or store indices
```

[Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.jVFLbsIwEN37FE-gSomEklB1RWiO0B6AosokE7Ca2JE_QRRx98o2pVHLorvxzLzPPM-FrDvXENa1sY1QFZvfOmbgcvoeqbZKV4wZq11t8aIawhnGNqtVnK19q0J9EF2jSZYQ0mLknSM84-mxxKVkLM_xKglc711P0i6wcxajoKPZLLcYlJDWeKBCT73Sp-us2KLmEq0mytioRIMj7z6SoO6drn-q4KKKuBRnBuQ5en4KYNgDYefalvRdVYab4KbYZt-3ZJoM6ZGSZVGkZaR0hsBbSzoQM8QoBi2kbZPZQ_MmZ4ubhicLUaQluzDmk-m5kEk0-DdErZQ1yTJohfq3G_FJ1_EUfD8FvxWKbHDm8L7j9TS5sJkEkTQQ_mt16ifCwofE1P2NXw)

**Accepted: one argument, overlapping read-only views.** The views overlap, but nothing writes through them, so nothing frees.

```cpp
int sum(std::span<const std::span<const Node>> views) {
  int total = 0;
  for (std::span<const Node> v : views)
    // reads only, so overlap is fine
    for (const Node &n : v) total += n.value;
  return total;
}

std::vector<std::span<const Node>> views;
views.push_back(std::span<const Node>(roots));
views.push_back(std::span<const Node>(roots[0].children));
sum(views);
```

[Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.lVHLTsMwELz7K0ZUoESUBBCnpu0ncOAKCJlkQy1Su_JuUhXEvyNvClSAkLjtc2Z2duJ83fUNYV6zNC4szeSzwhvrD_OBaglxaQxL7GvBdWgIr2BpZrOxN0-lJeqV65pIvoLzgsF2PWGBq8sKb5UxZYkbss1Z8N0Og6MtY213CAPFzm5m8EFWzj9hG50QT8Hhs9RGIi5MQuV-nSlzUjmvg2fB91zVLEeOHK8GqkeC2A4LnFcGaEPED5zxigGz_aoBgLJEJNswkm5VtVcMx2idJ51SvC8UnPiEku9JTxfwhfqRuCNJH_3Yqsyb0bvW1vlsFPvT2BiCcHaR63aKb8_viw-3i0jsXmjfPlz-y5c0q0Gx6Xn18Gjr59_9yJQwV_Cy_DieIStC6yKLwkzx2Isapf_9H_jhNSORDm-i89JmR8fNnT-a6ufHv-TJtXc)

## Functions the library calls

**A callback that writes.** `std::equal` may hand `cmp` the same element as both arguments, so `a[0] = b[0]` would write through one view while it reads the other.

```cpp
bool cmp(std::span<int> a, std::span<int> b) {
  // a and b may be the same span
  a[0] = b[0];
  return true;
}

std::equal(vs.begin(), vs.end(), vs.begin(), vs.end(), cmp);
```

```text
example.cpp:17:65: error: std::equal may call 'cmp' with the same element as both arguments, and 'cmp' takes mutable views; two mutable views of one element are not allowed [SCX0031]
   16 |   return std::equal(vs.begin(), vs.end(), vs.begin(), vs.end(), cmp);
      |                                                                 ^
example.cpp:6:6: note: make cmp's parameters read-only: bool cmp(std::span<const int> a, std::span<const int> b)
    6 | bool cmp(std::span<int> a, std::span<int> b) {
      |      ^
```

[Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.bVDLbsIwELz7K0biEiREaI9A8yMRqtbOiljETvAjUCH-vdqkKlD15p31vHZhvelyw9hTd-yDTa2r1OIXjAP553lkk_pQKVWWiKnZbvmcqYOjL7TkGxg3ILWMSI4hZKSLNbxWuu872RYTSzZ761MFWuEPope4KaAsQRBJPalrftVVANWbAz6g681hp4DAKQePFDLv1F0p6xMcWV_MejJeayHc3lZ4vwtlcp4r7V9TVBij_Bjjesix_dRkTsV1KVBZgkPow3YuSyeOcDmR7hij5UvcIUd-amV6H5P4V4-Uj9sVY1xrPkrOldixb35e_6DGDUsp9w0)

A lambda or function passed to an algorithm, and operators like `<`, `==` and `=`, follow one contract:
- its reference and view parameters may be the same object;
- where the library stores its result back over an argument (`std::transform` in place, `std::accumulate`), the
  result can't borrow from the arguments;
- a `mutable` one doesn't keep a view or iterator from one call to the next.

## Writing lifetimes yourself

When a body is in another file, or a class holds borrows that die at different times, use these annotations:

| Annotation | Says | Needed when |
|---|---|---|
| `[[clang::lifetimebound]]` on a parameter: `std::string_view first(const std::string &s [[clang::lifetimebound]]);` | the result borrows from this parameter | a declaration with no body returns a borrow of only some of its arguments |
| `[[clang::lifetime_params(key, val)]]` on a class, `[[clang::lifetime(key)]]` on each field | the class holds borrows with these lifetimes, and which one each field has | a class holds a borrow; each field is then tracked on its own |
| `[[clang::lifetimes(key = a, val = b)]]` on a function | which argument fills which lifetime of the result | a declaration with no body returns a class with lifetime parameters |
| `[[clang::lifetime_capture_by(out)]]` on a parameter | the parameter is stored in `out`, so it must outlive `out` | a function stores a borrow into a container of views it is passed |

**Lifetimes per field.** Each field carries its own lifetime, so returning `e.v` (from the caller's `name`) is fine and returning `e.k` (from the local `key`) is refused.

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

[Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.vZHBasMwEETv-oohgWJR09zlOrd-RTBBkdeJkSwVSbYJIf9e5JTUrX3udXaYfbO7ba0yfU14VyHWrduz7VMJ0bf2vFSOQ0vjnrEQfa8iDgdlpD0LYdqGYtvR8VN62YVM0zXHIA2vKnzY6K-4MSztyZcsIdZCzDZAF6v278SFfUj2aU_GUaKmRvYm_ojL_HwlhENAZ5rnGLKB43Zn94KxBcXUDiXk1BAlTryq2KNlJzVlytkQ5_l4kTlW1BMv0in_ckjT09E1azlWdsSnW87lB89MyTZabDhekfzPM4BQPgin99iUlYa7HZwWGHBy3rsxoPGum8Y5xkurLogXgpLGkIcbbWCAp9h7C3obCnZfKaHp-s8VyHvnBfTvFoncOCVN2jDn1on7Cw)

**A parameter stored in another.** The annotation marks `s` as stored in `out`, so every call is checked to store only what outlives the vector.

```cpp
void keep(std::vector<std::string_view> &out,
          std::string_view s [[clang::lifetime_capture_by(out)]]) {
  out.push_back(s);
}

std::string kept = std::string("kept name");
std::vector<std::string_view> names;
// ok: kept outlives names
keep(names, kept);
{
  std::string tmp = std::string("temporary name");
  // error: names outlives tmp
  keep(names, tmp);
}
std::printf("%zu\n", names.size());
```

```text
example.cpp:20:17: error: local variable 'tmp' does not live long enough [SCX0215]
   18 |     keep(names, tmp);                 // error: names outlives tmp
      |                 ^~~
```

[Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.dVDLbsIwELz7K1ZBrRIJkXug_AigKCQLXSV-yLtOBRX_XsUuNKWqL_aOxzPjWZBph9AhbFqWjuxWLR4Iiydz_ovUI-HHHB6xFeu3SpUlMBADi_XYARmwQZbAFhh0YJnGgUac9pUaLXXQI7qcpauqpLKJ57kRvE4iCh7rmQEMu107NOZcVQOdUEhj3TZOgsf6eMltkOJwKOBTQTR2gd_rY9P2ORdrdVOKjIBuyOSJM9OHHp3A2xzKs4iZRmNWrO_0f8NPPJ5oZQm2r5Lgdw2cbhWkFuKwjIwoPGX5nUa0ew4jqJ31jb_MEkUz9N76Kjn8GIp2kTA3FO3is9v9M86TkVOevVzD3mTLpLFiumJexMa-AA)

## Irregular library APIs

The standard library doesn't follow a single convention. Some iterator pairs must come from one container, a returned
reference is tied to only some arguments, and `map::insert(hint, value)` needs a hint from that same map. Safe C++
handles each kind without annotations in your code. Which standard library calls may free or move memory is built into
the compiler, as Rust's standard library marks it with `&mut self`. Facts about other libraries' types, such as which
are views, may cross threads, or which methods may free or move elements (the `SafeCXXEffect` key:
`reads`, `keeps-elements`, `invalidates`), go in an [API notes](https://clang.llvm.org/docs/APINotes.html) file next to the
library's headers, written once per library.

| Code | Safe C++ | How |
|---|---|---|
| `std::find(a.begin(), b.end(), x)` | refused | the ends of a range must come from one container, checked at the call |
| `std::all_of(a.begin(), a.end(), p)` | accepted | |
| `int &r = m.at(std::string("k"));` | accepted | the result is tied to `m` only, worked out from the body |
| `const int &r = std::max(a, 2);` | refused | the result may point into the temporary `2` |
| `m.insert(n.begin(), {1, 2})` | refused | the hint must come from `m` |
| `auto it = m.find(k);` | refused | map iterators are not bounds checked; use `at()`, `contains()` or a range-for loop |
| `f(vec[0], vec[1])` with `const int &` parameters | accepted | the mutable `operator[]` is chosen, but it doesn't free anything, and both parameters are `const` |

## What this relies on

These rules hold because Safe C++ is a subset of C++. Each construct below is refused because it would let a borrow
hide from the analysis, or break an assumption the rules rely on:

- **`const_cast` and `mutable`.** Rule 2 lets two `const` arguments overlap, and a `const` method call never ends a
  borrow. Both need `const` to mean nothing is written.
- **Unions, `reinterpret_cast` and C casts.** They let the same bytes be read as another type, such as an integer as a
  pointer, which no borrow tracking can follow. So C++'s strict aliasing rule never comes up.
- **Code compiled without `-fsafe-cxx`.** A call is checked against the callee's signature, so the callee's body
  must be checked too: every function a safe file calls is defined in a safe file, is in the standard library table,
  or is `__unsafe` with its lifetimes written out. Rust has the same assumption: code outside the checker is
  `unsafe`.
- **Hand-written copy and move assignment.** The standard library may assign an object to itself, and an operator
  that frees before it copies then reads freed memory. `= default` is always correct.

Bounds checks come from hardened libc++, and the [thread rules](safe-cxx-rules.md#threads) rule out data
races. The full list is in [Safe C++ rules](safe-cxx-rules.md).

