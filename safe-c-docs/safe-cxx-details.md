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

[Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.jVFLasMwEN3rFENCwYbg2KWrOPUR2gO0oSjyuBG1JaOPQ1py947kODUlhYIW0sy8zzwtpRKtrxG2wrpa6ootrxXbczV_DyicNhVj1hkvHDxpqn4xAEJuNmN3G4oViINsa4OqpK5UDgbeeoRHeLgv2blkbL2GZ4XAzbvvULkV7D0NSTzal2IHvSaMDUANHXbanC69fAeCK2gMYsYGLWs48vYjifrB7fbnFn1UIy6NLkmz46cIBndAkmwaNDdVaXoSpJNN22QGLZoBkyLP03Kk9JbWaBwRBeIpjN4QTZMs7upXtVhdNQJZjILQZ8ZCMh2XKkn_iNFo7WxSRK14_-1GfuKlPQffTqGctsp6bw9vey7mycXJJIqk6b9H535GWPyQMfWw4zc)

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

[Open in the Safe C++ playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.lZHPTsMwDMbveQprE6gVoxuIU7f1EThwBYSy1KURXVLFaaeBeHcSt2wTGkjcEv_5_PnnqTaq6UqElSJfaluI6SFCrTSn_x6Vt64QgrzrlId7G6IfAiB05vmQXcVgAarWTenQLENWGw-9bDqENdzdLsXnUoj5HB5QltfWNHvoNe4ItnIPtkfXyDYHY32tzSvsnPZIMyB7CFUOkTIRVanbJjw7Ol0pa8jDzz_7KYYZKbuNnd562QQ_i2iwsg6Ss33QQz62hjqAYNsF2wTRN7saHYMmqLRBrmK9owpcmqgyKMA4-moNJmMq0YFD3zkzpAIgwdttpTZJ-gtgZ62n5Cbl7vh-XDxn39Qzh6TfcUyfNv9FJ9byI2s7ql82Ur2dp5LwwJTFA5ERAYGvMUBwoSzKzGDTecbFV_6f-Ok26XGL1gUwVTK5KJ_MZMb3H66TRmpf)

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
| `[[clang::lifetimebound]]` on a parameter: `std::string_view first(const std::string &s [[clang::lifetimebound]]);` | the result borrows from this parameter | a declaration without a body returns a borrow of only some of its arguments |
| `[[clang::lifetime_params(key, val)]]` on a class, `[[clang::lifetime(key)]]` on each field | the class holds borrows with these lifetimes, and which one each field has | a class holds a borrow; each field is then tracked on its own |
| `[[clang::lifetimes(key = a, val = b)]]` on a function | which argument fills which lifetime of the result | a declaration without a body returns a class with lifetime parameters |
| `[[clang::lifetime_capture_by(out)]]` on a parameter | the parameter is stored in `out`, so it must outlive `out` | a function stores a borrow into a container of views it is passed |

**Lifetimes per field.** Each field carries its own lifetime: see the example under [rule 4](memory-safety.md#cxx-4).

**A parameter stored in another.** The annotation says that `s` is stored in `out`, so every call is checked to store only what outlives the vector.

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

### Lifetimes, by example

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
really matches its annotation.

**Calling a method uses the whole object.** Below, `b` changes, so `v` may dangle while `k` is still fine:

```cpp
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  size_t key_size() const {
    return k.size();
  }
  [[clang::lifetimes(return = key)]] std::string_view key() const {
    return k;
  }
};

size_t f1(std::string &a, std::string &b) {
  Entry e = make(a, b); // k points into a, v points into b
  b += "x";             // may move b's buffer, so v may dangle
  return e.k.size();    // fine: reading k only needs a
}

size_t f2(std::string &a, std::string &b) {
  Entry e = make(a, b);
  b += "x";
  return e.key_size(); // error: a method call uses all of e, including v
}

size_t g(std::string &a, std::string &b) {
  Entry e = make(a, b);
  std::string_view k =
      e.key(); // key() returns only the 'key' lifetime: k points into a
  b += "x";
  return k.size(); // fine
}
```

To call a method after one source changes, get what you need first, like `g` does. Rust refuses `f1` too.
[Try it in the playground](https://safe-c-project.github.io/playground/#lang=cpp&code=d.pVPRauMwEHzXVwwtNC4XUq6PzqVv9xWlBNleJ8KyVCTZbVry77ey3NRNXDjuAiZid3ZndrS6VqbUXUX45YNTZvcgrs8i217Ry4MQd3f4bYI7YG915RFeLGLGLyFNBZLlHtYQSmnwbJUJ4M9ColJ1TY44kPqtBP93ZcDjY6ml2eW5VjUF1dL2WTrZ-qyhwxK91LdPTyPlu8AlPOIixIcqzyda0axn4WPHC3gf4V690TaAW27jMbtFaY0PAzPgKHTOoFmlXCw4znH4bERu8K04OnzTPHU9rgerm2SiH11kP74EipWYIefezCwH8_hQsACRDGxlQ1kinSjCDWNnogVPKEZH6p_ZecUZdhgj0RCzDlSM4ib4i0G4tsCPDa5er9aY_ri2lazc9oRi4VF0cY-YnfduyFQ8vSZxMpBWp_sZ62tlKOe0rKLUhvdTH2CIeH2lOH6OeP_vI07lf5FyWqTBBXLOupxfQ0thbyt-JVqj88RC-GBr0BLp3UXGfiJu91_aLtcPG5H8HTSO8tJSJvE-2RT2hAXHF_jYr_z8Ludn_7yE8QZ4mD8).

If your class only holds one view, you can leave the annotations out. `std::vector`, `std::optional`,
`std::array`, `std::deque` and `std::span` of these classes are checked too. Not supported yet: maps and
sets of views, containers of containers of views, and saying one lifetime outlives another.

## Everything that is refused

| Refused | Write instead |
|---|---|
| `new`, `delete`, raw memory functions | `std::make_unique`, `std::make_shared`, a container |
| `reinterpret_cast`, `const_cast`, C casts, `static_cast` down a hierarchy (except a socket address, below) | `dynamic_cast`, `std::bit_cast` between integers (not `bool`), `std::byte`, `float`, `double` and arrays of those |
| Pointer arithmetic, `&x`, indexing a raw pointer or C array (except comparing two addresses, `&a == &b`, reading a const table, and the socket and argv forms, below) | references, `std::array`, `std::vector`, `std::span` |
| Unions, `mutable` | `std::variant`; const methods that don't change anything |
| A field that holds a borrow; a container of references or iterators (`optional<int&>`), a map or set of views, or a container of containers of views | an owning type, a view class, or one of the containers of views below |
| A lambda that captures by reference and can outlive the call | capture by value, pass it to a standard algorithm, or keep it in a local that is only called |
| Changing an object through `std::shared_ptr<T>` | `std::shared_ptr<const T>`, or a single owner |
| Stepping a map, set, list or deque iterator by hand | `at()`, `contains()`, range-for, a standard algorithm |
| An iterator range other than `X.begin(), X.end()` | the `std::ranges` form with the whole container, or `std::span(v).subspan(i, n)` |
| A class of our own given to a library function (`std::ranges::sort(s)`), unless each of its `begin`, `end`, `size`, `data` (and `c`, `r`, `s` forms, `empty`) is `return v_.begin();` on one standard container field, without a base, friend or free function of those names | pass the container member it ranges over |
| `*p` or `p->` on a local `std::unique_ptr`, `std::shared_ptr` or `std::optional` that may be null, or a local `std::expected` or `safe::result` that may hold an error (one from a call, `std::unexpected` or `safe::fail`, or an unchecked copy). A local `std::optional` may be empty when it is default-constructed, built from `std::nullopt`, returned by a call other than `std::make_optional`, copied from one that may be, or passed to a function by non-const reference; the check applies wherever `*o` appears (`for (int i : *o)`, `(*o).size()`). A `std::optional` or `std::expected` parameter may always be empty, however it is passed, and so may a call's result used directly (`*f()`). So may a member (`s.o`, `p->o`), and a check on one lasts until a call is given something it could change the object through. That includes the right side of `if (o && take(o))`, a view or lambda made from the object earlier, and a class whose const method writes through a reference it holds. An element (`*v[i]`) doesn't have a name to check, so give it one: `auto &o = v[i]; if (o)` | check it first (`if (e)`, `if (!e) return ...;`, `e.has_value()`), or `e.value()`, which throws on an error |
| Passing a `std::unique_ptr` or `std::shared_ptr` that may be null (`f(nullptr)`, `f({})`, an unchecked local, a `_Nullable` call result) to a parameter not declared `_Nullable`, or to a function the call doesn't name (a function pointer, `std::function`, the constructor `std::make_unique<T>(...)` or `emplace` calls). The function uses its parameter without checking it | declare the parameter `std::unique_ptr<T> _Nullable p`, and the function checks it before use; or pass `std::make_unique<T>(...)` or a pointer checked non-null |
| Returning a `std::unique_ptr` or `std::shared_ptr` that may be null (`return nullptr;`, `return {};`, a local or `_Nullable` parameter that was not checked, a `_Nullable` call result) from a function whose result is not declared `_Nullable` | declare the result `std::unique_ptr<T> _Nullable f()`, and callers check it before use; or return `std::make_unique<T>(...)` or a pointer checked non-null |
| `std::move` of a `std::unique_ptr` or `std::shared_ptr` that stays reachable after the move: a member not declared `_Nullable` (outside a move constructor or `&&` method of its class), an element reached through a reference a call returns (`v[i]`, `v.at(i)`, `v.front()`, `v.back()`, `*it`, `std::get<0>(t)`, an accessor), or a member of a std class (`p.first`). A function whose return type is declared `_Nullable` may be moved from. Elements without a null state (`int`, `std::string`, a container) may be moved | `std::exchange(v[i], std::make_unique<T>(...))` to take it and put a new value in, or hold `std::optional` elements and check them before use |
| Making a `std::unique_ptr` or `std::shared_ptr` element without a value (`std::vector<std::unique_ptr<T>> v(3)`, `resize(n)`, `emplace_back()`, `m[key]` on a map, `std::array<std::unique_ptr<T>, 2> a{}`), or storing one that may be null as an element. Other code reads elements without checking them | store `std::make_unique<T>(...)` or a pointer checked non-null; `m[key] = value` is accepted, and `m.at(key)` or `m.find(key)` reads; to shrink, use `erase`; for elements that may be null, use a struct with a `_Nullable` member |
| Reading a smart pointer or `std::optional` that a lambda may have emptied: a local that a by-reference lambda resets or moves out of, after any call that could run the lambda; or a captured one that the lambda itself empties, since it may be called twice | check it after the call, or at the start of the lambda (`if (p)`) |
| `std::isalpha`, `std::toupper` and the rest of `<cctype>` on a value that may not be a character (a plain `char` may be negative), or passed by name to an algorithm. They look the value up in a table | `std::isalpha(static_cast<unsigned char>(c))`; in an algorithm, a lambda that does the same |
| Mutable globals and statics, except a `thread_local` number or enum defined in the file; C varargs, `std::exit` | a parameter, a variadic template, returning from `main` or `std::_Exit` |
| A coroutine whose promise is not from a trusted header, `std::coroutine_handle`; a coroutine lambda with captures; a coroutine parameter it can write through (a non-const reference or writable view, except a reference to a class API notes declare `shareable`) or a non-const member coroutine; `co_yield` or `co_return` of a reference, view or iterator | `safe::generator<T>` from `<safe/generator.hpp>`, whose result borrows every reference, view or iterator parameter and `*this`; parameters instead of captures; const references, read-only views or values; `T&` when `T` is `shareable` in API notes (its non-const members are claimed safe while others hold borrows of it, as Rust takes `&T` for a `Sync` `T`) |
| `co_await` of anything but a task (a user-written awaiter, or one not from a trusted header); a `co_await` whose result is a reference, pointer or view, unless the awaiter is a view class and the result a reference or view (then it borrows what the awaiter borrows: `auto lk = co_await m->scoped_lock();` borrows the mutex); a lock guard (`std::lock_guard`, `unique_lock`, `scoped_lock`, `shared_lock`, a `safe::guarded` or `safe::synchronized` guard) alive across `co_await`; a value that is not safe to send to another thread alive across `co_await`: a variable in scope, a temporary or an operand of the same expression (a view or iterator, `std::shared_ptr<T>` of non-const `T`, a reference to an object several threads may not read at once, the iterators of a range-for whose body awaits); a task parameter, or `*this` of a member task, like that | `safe::task<T>` from `<safe/task.hpp>`, run with `safe::sync_wait`: its result borrows every reference parameter and `*this` like a generator, and a suspension doesn't end any borrow; end the guard's scope before the `co_await`; owned values or const references; an index loop over a const container |
| A constant library global that holds a raw pointer, reference, view, iterator or `std::function` anywhere in its type | take the object as a parameter |
| Changing `argv`, `argc` or `argv[i]`, calling `main` | copy what you need into a `std::string` or a local variable |
| A raw pointer and a length given to a library function (`read(fd, p, n)`), except `x.data(), x.size()` of one buffer given to a std stream method (below); any pointer given to POSIX I/O (`send`, `recv`, `bind`, `poll` ...) | the `safe::` wrappers in `<safe/fd.hpp>`: `safe::recv(fd, buf)`; a container's `data()` and `size()` in one stream call |
| `std::getenv` outside an `if` condition variable; `setenv`, `putenv`, `unsetenv` | `if (const char *v = std::getenv("NAME")) { ... }` |
| A `std::filesystem::directory_iterator` other than as a range-for range | `for (const auto &e : std::filesystem::directory_iterator(dir))` |
| A `std::function` or `std::any` holding a borrow | capture or store by value |
| A borrow taken inside a `try` block (nested blocks and inner `try` statements included) used in one of its handlers, or after the `try` on the handler path. Entering a handler ends every such borrow whatever it points to, because the unwind may have destroyed it; borrows of a reference parameter's target or of `*this` stay, since the caller owns them | take the borrow before the `try`, or again in the handler |
| `iter_swap` or `iter_move` of our own; a `swap` whose parameters (and object, for a member) could name one object: two of one type, base and derived, a template, or any taken by value or const reference | the standard `std::swap`, or a swap of another type by non-const reference (`void Binary::swap(std::vector<char>& r)`) |
| A parameter that is a non-const reference to a pointer, view or iterator. A forwarding reference (`OutputIt&& out`) deduced as one is allowed when the function only reads it: copies it, calls const methods, or passes it by value, by const reference or to another such parameter | return the new view or iterator |

Each error message gives the replacement, so most fixes follow from the message alone.

A default argument runs in every call that leaves it out, so it is held to the same rules as a function body,
also on an `__unsafe` function; a template's default argument is checked for each instantiation.

## C strings

`std::string`, `std::string_view` and streams take a raw `const char*` only when it is a string literal, a
`std::string`'s `c_str()`, or a variable with static storage initialized from a string literal: a pointer to
const that is itself const (`const char* const kMsg = "bad file";`, with or without `constexpr`) or a `constexpr`
char array (`constexpr char kMsg[] = "bad file";`), at namespace scope, as a static member or as a static local. A
static member needs its initializer where it is declared (`inline static const char* const`), not in a later
definition. A const char array of any storage initialized from a string literal (`const char buf[] = "hi";`, also a
local) is a C string when named directly; a view of a local one may not outlive it. `std::source_location`'s
`file_name()` and `function_name()` are C strings too. Refused: a pointer that is not itself const (`const char* k`
can be set to anything later), a pointer variable a local array decayed to, an array that is not const or was built
from a braced list (it might not have a terminator), and any other initializer (`static const char* const k = s.c_str();`).
A string literal may also go through the library to one `std::string` element when it is that element's only
argument: `std::pair<std::string, std::string>{"a", "b"}`, `std::optional<std::string>{"a"}`, `v.emplace_back("a")`,
`v.emplace(pos, "a")` and `m.try_emplace(k, "b")`. Two literals for one element (`v.emplace_back("a", "b")`) stay
refused: that is `std::string(first, last)` over two unrelated arrays.

An array of known bound, such as a parameter `const char (&s)[N]`, carries its size in its type. `std::span(s)` and
`std::span<const char, N>(s)` view all of it, and `std::string_view(s, n)` is allowed when `n` is a constant no larger
than `N` (`N - 1` leaves out the terminator; in a template, the check is made for each `N`). A length known only at run
time, a span built from a pointer and a count, or a plain pointer is refused.

## Const tables

A const array of numbers with static storage and a known bound may be read by index, named directly:
`static constexpr char hexDigits[] = "0123456789abcdef"; ... hexDigits[v & 0xf]`, at namespace scope, as a static
member or as a static local. A constant index must be inside the array; a run-time index is checked when it runs, and
one outside the array stops the program. Refused: a local array, an array that is not const, an array of pointers or
of rows (`grid[i][j]`), a pointer the array decayed to, and an array whose bound is not known where it is read
(`extern const char k[];`).

A const table may also point at other const tables, as generated Unicode tables do:
`static const URange16 Greek[] = {...}; const UGroup groups[] = {{"Greek", Greek, 2}};`, with `UGroup` a view class.
This is Rust's `static` holding `&'static` borrows. Each pointer or reference in it, after the compiler has built the
value, must be null or point inside a string literal or inside another such table: const all the way down (no
`mutable` field), not volatile, not `thread_local`, built at compile time, with its definition visible. A declaration alone (`extern const UGroup groups[];`) stays refused, since its definition may be in a file that is not checked. The initializer
gets the checks a function body gets, except that braced lists may build view classes. A table of structs is then read
by row like a table of numbers (`groups[i].n`), and a pointer field is read through a method of the view class. Indexing
the pointer field (`g.r16[j]`) stays refused: the compiler does not know that the count beside it is the pointee's
length, so a `std::span` over the pair is built in an `__unsafe` method annotated `[[clang::lifetimebound]]`. Refused: a pointer to a mutable, volatile,
local, heap or temporary object, one past the end of an array, a non-const pointer field (`const_cast`), and a table
that is not const or is built at run time.

## Output iterators

An algorithm writes through its output iterator without a bounds check, so the output must be one that cannot run
past the end: `std::back_inserter(out)` or a stream iterator. The one plain iterator allowed is an in-place unary
transform, `std::transform(s.begin(), s.end(), s.begin(), f)` with the same `std::string`, `std::vector`,
`std::array` or `std::deque` variable: each result goes over the element it was computed from. The transform still
counts as assigning every element, so views into the elements end. The ranges form,
`std::ranges::transform(s, s.begin(), f)`, is refused (it passes `s` itself to the call along with an iterator into
it); write the iterator form. Any other output (`s.begin() + 1`, another container, a binary transform) is refused.

## Lambdas

- A lambda passed straight to a standard algorithm or `std::ranges` algorithm may capture by reference, but it may only
  read what it captures (scalars excepted).
- A lambda kept in a local variable may capture locals by reference and change them, as long as the variable is only
  called or handed to an algorithm. The checker treats each call as a write through every capture. It may not
  capture a view, a trusted class object or a container of them: a call could give it new borrows the checker does
  not see. Such a lambda may
  also capture `this` in a const method and const reference parameters, which it can only read.
- A lambda, function or function object the library calls (and your `<`, `==`, `=` and `swap` on types the library
  sorts, compares or moves) is checked as if the library might pass one object as two arguments:
  - writing through one parameter while using another is refused; take parameters by value or as views of const
    (`std::span<const T>`);
  - every way the object can be called is checked: its own or inherited `operator()`, and a conversion to a function
    pointer or reference, own or inherited. A parameter can write if a non-const reference, pointer or view is
    anywhere inside its type (`std::optional<std::span<T>>`, a struct holding a span). A type the checker cannot see
    into, or a callable wrapped in another library type (`std::reference_wrapper<std::function<...>>`), counts as
    one that can write;
  - where the library assigns the result back over an argument (`std::transform` in place, `std::accumulate`,
    `std::reduce`, `std::ranges::fold_left`, the scans), returning a reference or view into an argument is refused;
    return by value. Projections (`std::ranges::sort(v, {}, &P::name)`), `std::max` and `std::min` may return
    references;
  - a `mutable` lambda may not keep a view, iterator or container of views from one call to the next; keep an index.

## View classes

A class with a reference or view field (`string_view`, `span`, an iterator, another view class) is a view class, and
doesn't need an annotation. With `[[clang::lifetime_params]]`, each borrow is tracked on its own. A raw pointer field
alone does not make a view class. The checker tracks it the way it tracks a
`string_view`: the view may not outlive what it refers to, and changing that object ends the view. A view class doesn't have
destructor and no assignment operator of its own (so an output iterator that appends, `*it = c`, cannot be a view
class: use `std::back_inserter`). It may hold another view class as a field (one without lifetime parameters); the
outer view then borrows everything the inner one borrows, as one borrow.

The class's own methods may read the fields of another object of the class (`other.p_`); the value read borrows what
that object borrows, as a method's result would.

## Containers of views

`std::optional`, `std::vector`, `std::array` and `std::deque` may hold views: `std::string_view`, `std::span`, view
classes, and classes with lifetime parameters. A `std::span` may view such elements. The checker treats the container
as one value that borrows everything any element borrows:

- `push_back`, `insert`, `emplace`, `resize`, `assign`, `swap`, copying and assigning add the new elements' borrows.
  The container may not outlive any of them. `operator=`, `clear` and `reset` start over.
- An element taken out (`v[i]`, `front()`, `*o`, `value()`, range-for, an iterator, a span, a function given the
  container) carries the same borrows.
- An element is replaced only through the container's own variable (`v[i] = t`, `*o = t`). Writing a view through an
  iterator, a span or any other reference is refused, and so is handing the library an iterator or span that can write
  (`std::fill(v.begin(), v.end(), t)`, `std::copy` into `v.begin()`, an inserter). `std::ranges::fill(v, t)` and
  algorithms that only reorder (`std::ranges::sort`) are allowed.
- When the container gains borrows, references and iterators into it end, and so do references to the container itself.
- A class with several lifetime parameters is tracked as one: the container borrows all of them together.
- An optional must be checked before `*o` or `o->`. Structured bindings of a `std::array` of views are refused; index
  it instead.
- A view class may not hold a span or iterator over views as a field: a field carries one borrow, and those carry two.
- Assigning a view variable ends references to it (`const std::string_view &r = sv; sv = s;` ends `r`).
- Two views where one can write into what the other covers may not be in one container (`std::span<Node>` over `r`
  and over `r[0].children`, or the same `r` twice). Views of separate objects, and read-only views, may. This holds for
  every way the container gains an element. A container of views passed to a function is compared with the other
  arguments by what its elements borrow.
- `std::remove_if`, `std::unique` and `std::erase_if` over a container of mutable views are refused: their moves can
  leave two equal views.

## Memory resources (std::pmr)

`std::pmr::vector`, `string`, `deque`, `list`, `map`, `set`, `unordered_map` and `unordered_set` are allowed, with the same
member rules as their `std::` versions. A container borrows the memory resource it was built with, and the borrow checker
keeps it from outliving that resource. The rules are the ones `safe-c-lean/SafeCxx/Pmr.lean` proves sound (`pmr_sound`): no
allocation, free or read through a container ever touches a released or destroyed arena, and no swap mixes two resources.

The resource argument must be one the checker can follow:

- none, `std::pmr::get_default_resource()` or `std::pmr::new_delete_resource()`: the default resource lives as long as the
  program, so the container doesn't borrow anything and may be returned or kept anywhere;
- `&a` for a local `std::pmr::monotonic_buffer_resource`, `unsynchronized_pool_resource` or `synchronized_pool_resource`
  (an arena's own upstream resource follows the same rule);
- a `std::pmr::memory_resource *` parameter annotated `[[clang::lifetimebound]]`. Callers are held to the same rule, and the
  result may borrow what they pass.

```cpp
std::pmr::vector<int> squares(int n, std::pmr::memory_resource *r
                              [[clang::lifetimebound]]) {
  std::pmr::vector<int> v(r);
  for (int i = 0; i < n; i++)
    v.push_back(i * i);
  return v;
}

int sum(int n) {
  std::pmr::monotonic_buffer_resource arena;
  std::pmr::vector<int> v = squares(n, &arena); // on the arena, gone with it
  int s = 0;
  for (int x : v)
    s += x;
  return s;
}
```

What each operation does to the resource:

| Operation | Resource of the result |
|---|---|
| copy (`auto c = v;`) | the default one: the copy may be returned |
| move (`auto w = std::move(v);`) | `v`'s: `w` borrows the arena too |
| assignment, `clear()`, `push_back`, `insert`, `emplace` | the target keeps its own; elements are rebuilt on it |
| `swap`, `splice`, `merge` | accepted only when the checker sees both built on the same local arena, or both on the default resource (SCX0212) |
| `iter_swap`, `swap_ranges` on std::pmr elements | refused (SCX0212) |
| `a.release()` | invalidates every borrow of `a`: a container still on it may not be used or destroyed after |
| the arena's end of scope | the same: a container on it must end first |

A field of a class is on the default resource unless it is annotated `[[clang::lifetime]]`, so whatever builds it must be too
(SCX0214): a fresh container without a resource, a copy, a move of one on the default resource, or the result of a function
lent no arena. The same holds for a `std::pmr` container passed by value to a parameter not annotated lifetimebound, which may
keep it in such a field. A std::pmr container may hold std::pmr containers but no other borrow (SCX0213): use the `std::`
container for `std::string_view` elements.

```cpp
struct Lines {
  std::pmr::vector<int> offsets; // on the default resource
};

Lines scan(int n) {
  std::pmr::monotonic_buffer_resource arena;
  std::pmr::vector<int> scratch(&arena); // transient work on the arena
  for (int i = 0; i < n; i++)
    scratch.push_back(i);
  Lines l{std::pmr::vector<int>(scratch)}; // a copy is on the default resource
  return l;
}
```

Refused: a `memory_resource *` from anywhere else (a library function, a variable, an unannotated parameter, a field), a
`polymorphic_allocator` on its own, `get_allocator()`, `allocate` and `deallocate`, a class deriving from `memory_resource` or
an arena, `set_default_resource`, an arena at namespace scope, and an arena or a container on one shared with another thread
(the thread rules refuse it: an arena is not thread-safe, and `synchronized_pool_resource` is used as an unshared one). A
`std::vector`, `std::optional` or other wrapper of std::pmr containers is not followed as a local or field. Unchecked code
that calls `set_default_resource` is outside the guarantee, like any unchecked code: the default resource is trusted to live
as long as the program.

## Threads

To let threads work on the caller's locals, use `safe::join` (`<safe/join.hpp>`): each thread gets a reference to one
object, the threads are joined before the call returns, and two threads never get the same object:

```cpp
std::vector<int> left = ..., right = ...;
safe::join([](std::vector<int> &v) { std::sort(v.begin(), v.end()); }, left,
           [](std::vector<int> &v) { std::sort(v.begin(), v.end()); }, right);
```

Threads are `std::jthread`, which needs libc++ 20 or later (Xcode 16's libc++ has none). A thread receives only what it owns. To share data between threads, use one of these:

- `std::shared_ptr<const T>`.
- A `std::atomic<T>` whose `T` may itself move between threads (`atomic<int>`, not `atomic<int *>`).
- A **monitor class**:
  - It has a `std::mutex` field, and all its other fields are private.
  - Every method that touches a field starts with `std::scoped_lock` (or `lock_guard` or `unique_lock`) on that mutex.
  - It reaches fields only through `this`.
  - A condition variable wait (`std::condition_variable` or `std::condition_variable_any`) may appear only at the
    start of a locked method: as statements (`while (!ready_) cv_.wait(l);`), as `bool b = cv_.wait_for(...);`, or
    last as `return cv_.wait_for(...);` or `if (cv_.wait_for(...))`.

## Known over-strict refusals

These are safe programs the checker refuses today. Each has a rewrite that compiles. We keep them refused for now:
accepting more code is where holes have come from, so each one waits until it can be opened with a generated test
that covers every variant.

| Refused | Rewrite |
|---|---|
| A lambda that captures by non-const reference, passed to your own function template (`each(v, [&s](Node &n) { s += n.value; })`) | a range-for loop, a std algorithm (`std::ranges::for_each`), or return the result from the lambda |
| A reference to an element kept while you change something inside that element (`Node &first = v[0]; v[0].children.push_back(x);`) | keep the index (`first = 0`) and read `v[first]` |
| Writing a view through an iterator or a library algorithm into a container of views (`std::copy` into `v.begin()`, `*it = sv`) | assign by index on the container's own variable, `v[i] = sv`, or `push_back` |
| In-place `std::ranges::transform(v, v.begin(), f)` or `std::transform(v.begin(), v.end(), v.begin(), f)` | `for (auto &x : v) x = f(x);` |
| A mutable reference parameter in a function the standard library calls (`[](int &a, int &b)` as a comparator) | take parameters by value or by const reference |
| `std::vector` and `std::deque` constructors that take an allocator | use the default allocator |
| `std::exchange(c, d)` on containers of views: the returned container is treated as also borrowing what `d` borrows | use `std::swap` |

The generated conformance gate counts the rest: programs it refuses that are safe by its own rules. About
1,100 container-of-view insertions, 410 library calls compared with the same work in a loop, 180 objects passed twice,
and 15 others. Report one that blocks real code as an issue.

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

Bounds checks come from hardened libc++, and the [thread rules](#threads) rule out data
races. The full list is in [everything that is refused](#everything-that-is-refused).
