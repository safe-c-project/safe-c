# Using C++ libraries

> This page is for C++. For C see [Using C libraries](types.md).

A third-party library's headers don't say which of its classes own memory and which only point into it, so code that
uses them is refused. PyTorch's `c10::IntArrayRef` is a view like `std::span`, but without telling the compiler,
`numel(v)` with a `std::vector` fails with "a temporary of a class that holds a borrow is not allowed".

You don't have to change the library. Put an `APINotes.apinotes` file in the directory of its header:

```yaml
# c10/util/APINotes.apinotes
Name: c10
Namespaces:
  - Name: c10
    Tags:
      - Name: ArrayRef
        SafeCXXKind: view     # like [[gsl::Pointer]]; use owner for a container, like [[gsl::Owner]]
```

Include the library as a system header (`-isystem`) and add `-fapinotes`. Now code that uses it is checked like code
that uses `std::span` and `std::vector`:

```cpp
std::vector<int64_t> v{2, 3};
numel(v);                 // ok
c10::IntArrayRef r(v);
v.push_back(4);
numel(r);                 // error: 'r' points into 'v', which a later call may move or free before 'r' is used
```

The library's own code is trusted, like the standard library: this checks your code, not the library's. A view
class's methods are trusted as written, so mark a class `view` or `owner` only if it really behaves like
`std::span` or `std::vector`.

## The standard library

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
