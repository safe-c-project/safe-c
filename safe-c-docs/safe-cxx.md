# Safe C++: a guide for testers

`safec++` (`clang++ -fsafe-cxx`) accepts a subset of C++20 in which use after free, out-of-bounds access, use after
move, overlapping mutable arguments and data races cannot happen. We want people to try it on real
files and tell us two things: code it accepts that is not safe (a hole), and safe code it refuses for no good reason (a
false positive).

## Trying it

`brew install safe-c-project/tap/safe-c` installs `safec++` beside `safecc` ([building](building.md)).

```sh
safec++ -fsyntax-only foo.cpp      # check only
safec++ foo.cpp -o foo             # build
```

Safe C++ needs libc++: its bounds checks are libc++'s hardening, which libstdc++ and MSVC's library do not have, so a file that
includes another standard library is refused. `safec++` uses libc++ (the macOS default; bundled in the Linux packages);
with plain `clang++ -fsafe-cxx`, add `-stdlib=libc++`.

For x64 Windows, download `safe-cxx-windows-x64.zip` from the [release page](https://github.com/safe-c-project/safe-c/releases).
Extract it, then run `bin\safec++.cmd foo.cpp` from an x64 Visual Studio developer shell
with the Windows SDK installed. This package checks code only (`-fsyntax-only`) against the included
libc++ headers; it does not build programs. A program built afterwards with MSVC and its standard library gets the
compile-time checks but not libc++'s run-time bounds checks, so an out-of-bounds index there is not stopped. For the
full guarantee, build with `safec++` on Linux or macOS.
To build the checker package locally from the same shell, install CMake, Ninja and Python, then run:

```powershell
pwsh -NoProfile -File clang/utils/safe-cxx/package-windows.ps1 -BuildRoot C:\path\to\build
```

Use a short build path. The script runs two smoke checks and leaves the staged files in the build
root's `package` directory.

Safe C++ works file by file. A Safe C++ file can include ordinary headers and link with ordinary C++; only the file
compiled with `-fsafe-cxx` is held to the rules. Code in system headers is not checked, the way Rust trusts the `unsafe` inside its
standard library, but checked code may call into it only where someone vouched for the API: the standard library
(hardened libc++), a listed C function at global scope, a class its author marked `[[gsl::Owner]]`, `[[gsl::Pointer]]`
(or `SafeCXXKind` in API notes) or `class __unsafe`, or a function or method declared `__unsafe`. Including a header
through `-isystem` does not by itself make its classes or functions callable.
A checked file may use a function or variable defined in another file only if that definition was also compiled with
`-fsafe-cxx` and declared the same way there, or its declaration is `__unsafe` (its author vouches for it). "The same
way" covers the type (the return type and an array's bound included), the lifetime contract (`[[clang::lifetimebound]]`,
`[[clang::lifetimes]]`) and the layout of the user classes the type names. Otherwise the link fails with an undefined
`__safecxx_defined_without_safe_cxx_or_differently.<name>.<hash>` symbol naming it. Inline functions and templates are
defined in every file that uses them and the linker keeps one body; if two files' bodies differ (a macro), the program
stops at startup. Within one file, every declaration of a function must state the same `[[clang::lifetimes]]`, and every
declaration of a class the same `[[clang::lifetime_params]]`. Not yet covered: a virtual call on a class whose methods
are defined in an unchecked file goes through its vtable and is not checked at link time.

## The model

Ownership needs no new syntax:

- **Owners**: values, `std::unique_ptr`, containers, `std::string`, `std::optional`, `std::variant`, `std::function`,
  `std::any`.
- **Borrows**: references, raw pointers, `std::string_view`, `std::span`, iterators, and classes marked
  `[[gsl::Pointer]]` (view classes).
- **Moves**: `std::move`. A moved-from local cannot be used until it is assigned again.

The borrow checker follows every borrow to its owner:

- A borrow may not outlive its owner.
- A borrow into a container ends when anything changes that container. This includes `push_back`, `erase`, assignment,
  and any call that takes the container by non-const reference.
- Two arguments to one call may not overlap if either can be written. `f(v, v[0])` with `v` taken by non-const reference is
  refused, and so is `std::swap(v[i], v[j])` (two elements of one vector); swap them with
  `std::iter_swap(v.begin() + i, v.begin() + j)`, whose iterators are bounds-checked.

Bounds are checked at run time by hardened libc++, and a failed check stops the program at once. Signed integer
overflow, division by zero and a shift by too much stop the program too; unsigned arithmetic wraps, as in standard C++.
Reading a local before it is written, falling off the end of a non-void function, and an operation the compiler can see
is undefined (dividing by a constant zero, shifting by a constant too large, dereferencing a null constant) are errors;
in an `__unsafe` function they stay warnings.

## What is refused, and what to write instead

| Refused | Write instead |
|---|---|
| `new`, `delete`, raw memory functions | `std::make_unique`, `std::make_shared`, a container |
| `reinterpret_cast`, `const_cast`, C casts, `static_cast` down a hierarchy (except a socket address, below) | `dynamic_cast`, `std::bit_cast` between integers (not `bool`), `std::byte`, `float`, `double` and arrays of those |
| Pointer arithmetic, `&x`, indexing a raw pointer or C array (except reading a const table, and the socket and argv forms, below) | references, `std::array`, `std::vector`, `std::span` |
| Unions, `mutable` | `std::variant`; const methods that change nothing |
| A field that holds a borrow; a container of references or iterators (`optional<int&>`), a map or set of views, or a container of containers of views | an owning type, a view class, or one of the containers of views below |
| A lambda that captures by reference and can outlive the call | capture by value, pass it to a standard algorithm, or keep it in a local that is only called |
| Changing an object through `std::shared_ptr<T>` | `std::shared_ptr<const T>`, or a single owner |
| Stepping a map, set, list or deque iterator by hand | `at()`, `contains()`, range-for, a standard algorithm |
| An iterator range other than `X.begin(), X.end()` | the `std::ranges` form with the whole container, or `std::span(v).subspan(i, n)` |
| A class of our own given to a library function (`std::ranges::sort(s)`), unless each of its `begin`, `end`, `size`, `data` (and `c`, `r`, `s` forms, `empty`) is `return v_.begin();` on one standard container field, with no base, friend or free function of those names | pass the container member it ranges over |
| `*p` or `p->` on a local `std::unique_ptr`, `std::shared_ptr` or `std::optional` that may be null, or a local `std::expected` or `safe::result` that may hold an error (one from a call, `std::unexpected` or `safe::fail`, or an unchecked copy) | check it first (`if (e)`, `if (!e) return ...;`, `e.has_value()`), or `e.value()`, which throws on an error |
| Mutable globals and statics, except a `thread_local` number or enum defined in the file; C varargs, coroutines, `std::exit` | a parameter, a variadic template, returning from `main` or `std::_Exit` |
| A constant library global that holds a raw pointer, reference, view, iterator or `std::function` anywhere in its type | take the object as a parameter |
| Changing `argv`, `argc` or `argv[i]`, calling `main` | copy what you need into a `std::string` or a local variable |
| A raw pointer and a length given to a library function (`read(fd, p, n)`), except `x.data(), x.size()` of one buffer given to a std stream method (below); any pointer given to POSIX I/O (`send`, `recv`, `bind`, `poll` ...) | the `safe::` wrappers in `<safe/fd.hpp>`: `safe::recv(fd, buf)`; a container's `data()` and `size()` in one stream call |
| `std::getenv` outside an `if` condition variable; `setenv`, `putenv`, `unsetenv` | `if (const char *v = std::getenv("NAME")) { ... }` |
| A `std::filesystem::directory_iterator` other than as a range-for range | `for (const auto &e : std::filesystem::directory_iterator(dir))` |
| A `std::function` or `std::any` holding a borrow | capture or store by value |
| `iter_swap` or `iter_move` of our own; a `swap` whose parameters (and object, for a member) could name one object: two of one type, base and derived, a template, or any taken by value or const reference | the standard `std::swap`, or a swap of another type by non-const reference (`void Binary::swap(std::vector<char>& r)`) |
| A parameter that is a non-const reference to a pointer, view or iterator. A forwarding reference (`OutputIt&& out`) deduced as one is allowed when the function only reads it: copies it, calls const methods, or passes it by value, by const reference or to another such parameter | return the new view or iterator |

Each error message gives the replacement, so most fixes follow from the message alone.

A default argument runs in every call that leaves it out, so it is held to the same rules as a function body,
also on an `__unsafe` function; a template's default argument is checked for each instantiation.

### C strings

`std::string`, `std::string_view` and streams take a raw `const char*` only when it is a string literal, a
`std::string`'s `c_str()`, or a variable with static storage initialized from a string literal: a pointer to
const that is itself const (`const char* const kMsg = "bad file";`, with or without `constexpr`) or a `constexpr`
char array (`constexpr char kMsg[] = "bad file";`), at namespace scope, as a static member or as a static local. A
static member needs its initializer where it is declared (`inline static const char* const`), not in a later
definition. A const char array of any storage initialized from a string literal (`const char buf[] = "hi";`, also a
local) is a C string when named directly; a view of a local one may not outlive it. `std::source_location`'s
`file_name()` and `function_name()` are C strings too. Refused: a pointer that is not itself const (`const char* k`
can be set to anything later), a pointer variable a local array decayed to, an array that is not const or was built
from a braced list (it may have no terminator), and any other initializer (`static const char* const k = s.c_str();`).
A string literal may also go through the library to one `std::string` element when it is that element's only
argument: `std::pair<std::string, std::string>{"a", "b"}`, `std::optional<std::string>{"a"}`, `v.emplace_back("a")`,
`v.emplace(pos, "a")` and `m.try_emplace(k, "b")`. Two literals for one element (`v.emplace_back("a", "b")`) stay
refused: that is `std::string(first, last)` over two unrelated arrays.

An array of known bound, such as a parameter `const char (&s)[N]`, carries its size in its type. `std::span(s)` and
`std::span<const char, N>(s)` view all of it, and `std::string_view(s, n)` is allowed when `n` is a constant no larger
than `N` (`N - 1` leaves out the terminator; in a template, the check is made for each `N`). A length known only at run
time, a span built from a pointer and a count, or a plain pointer is refused.

### Files, arguments, environment and networking

**Arguments.** `main(int argc, char **argv)` reads its arguments as `argv[i]` (checked against `argc` when it runs),
as `std::vector<std::string> args(argv, argv + argc);` (or `std::vector<std::string_view>`), or as a span,
`std::span<char *> a(argv, argc);` or `std::span(argv, argc)`. The operands must be main's own `argv` and `argc`,
and main must only read them: no assignment, no `++`, no non-const reference or address of either. `argv[i]` is
only read, never assigned. A span of argv is read as `a[i]`, `a.size()`, `a.empty()` or in a range-for whose
variable is a value or a const reference (`for (std::string_view s : std::span(argv, argc))`); its elements are C
strings. Calling `main` is refused.

**Environment.** `std::getenv` is allowed only as the initializer of an `if` condition variable that is only read,
and used only in the first branch, where it is a C string:

```cpp
std::string home;
if (const char *h = std::getenv("HOME"))
  home = h;
```

`setenv`, `putenv` and `unsetenv` are refused, so the string lives as long as the program.

**Files.** `std::ifstream`, `std::ofstream`, `std::fstream` and the string streams, built from a `std::string`, a C
string or a `std::filesystem::path`; `is_open`, `close`, `good`, `fail`, `eof`, `<<`, `>>` and `std::getline` into a
`std::string`. `rdbuf()` given to another stream is refused. A stream is owned by one thread: it may be moved into a
`std::jthread`, not shared with one.

```cpp
std::ifstream in(args[1]);
std::string line;
while (std::getline(in, line)) ++lines;
```

**`std::filesystem`.** `path` (`/`, `string()`, `filename()`, `extension()`, `parent_path()`), `exists`,
`is_directory`, `is_regular_file`, `file_size`, `create_directory`, `create_directories`, `remove`, `remove_all`,
`rename`, `copy_file`, `temp_directory_path`, with or without a `std::error_code&`. A `directory_iterator` or
`recursive_directory_iterator` is used only as a range-for range; anything else (`++it`, `*it`, a copy) is refused,
since `++` overwrites the entry `*it` refers to and `*it` at the end is not checked. A view of an entry may not
outlive its loop iteration.

```cpp
for (const auto &e : std::filesystem::directory_iterator(dir))
  names.push_back(e.path().filename().string());
```

**Sockets and descriptors.** POSIX I/O takes no raw pointer in checked code. Use the
[safe-cxx-std](#support-headers-safe-cxx-std) wrappers (`safe::send(fd, buf)`, `safe::bind(fd, addr)`,
`safe::poll(entries, timeout)` ...): they take a `safe::unique_fd`, a buffer and a `safe::address`, so no
pointer or length appears in checked code. A pointer given to `send`, `recv`, `read`, `write`, `poll`, `bind`,
`connect`, `accept`, `setsockopt`, `getsockopt`, `getpeername`, `getsockname`, `inet_pton` or `inet_ntop` is refused,
and the error names the wrapper:

```cpp
std::vector<char> buf(4096);
ssize_t n = recv(fd, buf.data(), buf.size(), 0);
// error: raw pointer passed to 'recv' is not allowed in Safe C++; use safe::recv from <safe/fd.hpp> instead
auto m = safe::recv(conn, buf); // safe::result<std::size_t>
```

**Raw bytes.** A std stream method that takes a pointer and a length (`read`, `write`, `readsome`, `get`,
`getline`) accepts exactly `x.data(), x.size()` of one `std::vector`, `std::array`, `std::string` or `std::span`
variable `x` of bytes (`char`, `unsigned char`, `std::byte`), when no other argument has a side effect or names `x`.
A different length, another buffer's `size()`, or a pointer kept from an earlier `data()` is refused.

```cpp
std::string s(n, '\0');
in.read(s.data(), s.size());
```

**Without pointers.** `socket`, `listen`, `accept(fd, nullptr, nullptr)`, `shutdown`, `htons`, `htonl`, `ntohs`,
`ntohl`, `fcntl(fd, F_GETFL)` and `fcntl(fd, F_SETFL, flags)` stay allowed. `FILE *` and `fopen` stay refused; use
the streams. `close(int)` is refused: a descriptor is a number any copy keeps, and after a close it names whatever
`open` or `accept` reuses it for. Hold descriptors in `safe::unique_fd`
([safe-cxx-std](#support-headers-safe-cxx-std)), which closes once; one from a raw `socket` stays open until the
program exits.

`signal(SIGPIPE, SIG_IGN);` as a statement, and no other `signal` (a handler runs in the middle of any code).
`errno` may be read and set, and `std::generic_category().message(e)` or `std::system_category().message(e)` gives its
text (`std::strerror` stays refused: it may return a buffer other threads overwrite). `std::print` and `std::println`
take `stdout` or `stderr` first, and `fflush` takes only those two. `getaddrinfo` is not listed: its result is a linked
list of raw pointers. `safe::resolve` ([safe-cxx-std](#support-headers-safe-cxx-std)) walks it and returns the
addresses by value; or walk it in an `__unsafe` function of your own that returns owned values.

### Const tables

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
length, so a `std::span` over the pair is built in an `__unsafe` method marked `[[clang::lifetimebound]]`. Refused: a pointer to a mutable, volatile,
local, heap or temporary object, one past the end of an array, a non-const pointer field (`const_cast`), and a table
that is not const or is built at run time.

### Locales

`std::locale::classic()`, a `std::locale` built from another locale or from a `std::string` name, copying, comparing
and naming one (`name()`), and `imbue` on a stream the code owns are allowed. `std::locale::global` is refused: it
changes the default locale every thread reads. Facets are refused: `use_facet` returns a reference into a locale that
can go first, and a locale built from a facet pointer deletes the facet.

### Output iterators

An algorithm writes through its output iterator without a bounds check, so the output must be one that cannot run
past the end: `std::back_inserter(out)` or a stream iterator. The one plain iterator allowed is an in-place unary
transform, `std::transform(s.begin(), s.end(), s.begin(), f)` with the same `std::string`, `std::vector`,
`std::array` or `std::deque` variable: each result goes over the element it was computed from. The transform still
counts as assigning every element, so views into the elements end. The ranges form,
`std::ranges::transform(s, s.begin(), f)`, is refused (it hands `s` itself to the call along with an iterator into
it); write the iterator form. Any other output (`s.begin() + 1`, another container, a binary transform) is refused.

### Lambdas

- A lambda passed straight to a standard algorithm or `std::ranges` algorithm may capture by reference, but it may only
  read what it captures (scalars excepted).
- A lambda kept in a local variable may capture locals by reference and change them, as long as the variable is only
  called or handed to an algorithm. The checker treats each call as a write through every capture. It may not
  capture a view, a trusted class object or a container of them: a call could give it new borrows the checker does
  not see. Such a lambda may
  also capture `this` in a const method and const reference parameters, which it can only read.

### View classes

A class marked `[[gsl::Pointer]]` may hold references, views and iterators. The checker tracks it the way it tracks a
`string_view`: the view may not outlive what it refers to, and changing that object ends the view. A view class has no
destructor and no assignment operator of its own (so an output iterator that appends, `*it = c`, cannot be a view
class: use `std::back_inserter`). It may hold another view class as a field (one without lifetime parameters); the
outer view then borrows everything the inner one borrows, as one borrow.

The class's own methods may read the fields of another object of the class (`other.p_`); the value read borrows what
that object borrows, as a method's result would.

### Containers of views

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

### Your own containers

A container library of your own is trusted the way libc++ is when it is included as a system header (`-isystem`).
Mark each container `[[gsl::Owner]]`; nothing else changes in the library. Its own code (raw storage, destructor, copies,
`swap`) is not checked, as with `std::vector`. The code that uses it is:

- A method that returns a reference or view borrows the object (`int &r = v[0];`), shared if the method is const. A free
  function of the library that takes the container borrows from it.
- A non-const call ends borrows into the container, except a method with a const twin of the same name and parameters
  (`operator[]`, `front`, `begin`), which only hands out what is inside. `begin()` and `end()` count as such
  methods without a twin: a range-for loop already relies on them not moving the elements. Two references from `v[0]` and `v[1]` are fine.
- A raw pointer from any of its methods (or a `[[gsl::Pointer]]` class's) is refused (`*v.end()`, `v.find(x)`, `v.data()`): it may point one past the last
  element. A range-for loop over the container is allowed even when `begin()` returns `T*`, since the loop stops at
  `end()` and the container cannot change during it. Use range-for, an index, or a method that returns a reference.
- Fields, private bases and member pointers stay out of reach, and an explicit specialization of a member is refused.
  A private base's method that the container re-exports with `using Base::m;` is the container's own method.
- A free function of the library that takes a raw pointer (`sort(a.begin(), b.end())`) stays refused.
- Such a container is not given to a thread: the library may share an allocator between threads.

The library answers for its own code: a method with a const twin must not move the elements, and indexing must check
its bounds.

### Threads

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

Which library classes threads may share is not written into the compiler: it comes from `safecxx-std.apinotes`, an
[API notes](https://clang.llvm.org/docs/APINotes.html) file installed next to the compiler's headers and loaded under
`-fsafe-cxx`. Its `SafeCXXThread` key marks `std::function` and `std::any` as never moving between threads,
`std::shared_ptr` and `std::weak_ptr` as Send only when what they share is Sync, and `std::atomic` as Sync. Each entry is
trusted input, reviewed like an `__unsafe` member. Another library can state the same for its classes in its own API
notes; writing `[[clang::safe_cxx_thread]]` in checked code is refused.

The same file can say what a library class is, with the `SafeCXXKind` key: `owner` (it owns what it holds, like
`std::vector`) or `view` (it borrows, like `std::string_view`), as if `[[gsl::Owner]]` or `[[gsl::Pointer]]` were
written in the library's header. Checked code may then hold the class and call its methods, and the borrow checker
tracks references into it as it does for std containers. An `owner` entry is a promise that the class checks its
bounds (as hardened libc++ does), so an entry is reviewed like an `__unsafe` member.
The std locks (`std::lock_guard`, `std::unique_lock`, `std::scoped_lock`, `std::shared_lock`) are views of their
mutex this way: a lock may not outlive the mutex it unlocks, in a `std::optional` or a container as on its own.
A view's constructor borrows the object any reference parameter names; for a library view of a plain object (a lock
of its mutex) the borrow is of the whole object, so `cv.wait(mu)` while a lock holds `mu` is fine.

```yaml
Namespaces:
  - Name: mylib
    Tags:
      - Name: Vec
        SafeCXXKind: owner
```

## Support headers: safe-cxx-std

For a few things real programs need, the standard library offers only a raw int or a raw pointer. The headers in
[safe-cxx-std](../safe-cxx-std) wrap them, so the code that uses them stays checked. They are plain C++17 (they build
with any clang++ or g++ at C++17, 20 or 23), and `safec++` passes their directory as `-isystem`, so their bodies are trusted like the
standard library's and need review like an `__unsafe` member. Checked code may call only what they vouch for: a method
of a `[[gsl::Owner]]` class, and a function marked `__unsafe` where it is declared (an `__unsafe` declaration in a
system header counts as vouched, as it does in a checked file). Results are `safe::result<T>`: under C++23 an alias of
`std::expected<T, std::error_code>`, before it a class with the same subset of its API, so the same code builds at
every standard. `-fsafe-cxx` accepts `-std=c++17` and later.

| Header | What | Why |
|---|---|---|
| `<safe/result.hpp>` | `safe::result<T>`: `explicit operator bool`, `has_value()`, `*r`, `r->`, `value()` (throws `std::system_error`), `error()` (a `std::error_code`), `value_or(v)`; made from a `T` or from `safe::fail(ec)` / `safe::fail(std::errc)`. `result<void>` for calls that return nothing | `std::expected` is C++23 only. `*r` and `r->` on a local that may hold an error are refused as for `std::expected`; before C++23 they also stop the program on an error (an unchecked temporary), as hardened libc++ does |
| `<safe/address.hpp>` (POSIX) | `safe::address`: a `sockaddr_storage` and its length, by value. `address::parse(ip, port)` for numeric IPv4 and IPv6 (anything else is `invalid_argument`), `to_string()` (`"127.0.0.1:80"`, `"[::1]:80"`), `family()`, `port()`, `==` | The socket calls take a `sockaddr *` and a length that must agree; the address keeps them together and only the headers pass them to the kernel |
| `<safe/fd.hpp>` (POSIX) | `safe::unique_fd`: owns a descriptor, move-only, closes it once in its destructor; `reset()`, `release()`, and `get()` for a C call no wrapper covers (a `const int &` that borrows the object). Made only by `safe::socket(domain, type)`, `safe::open(path, flags)` and `safe::accept(listener)`, which returns `result<std::pair<unique_fd, address>>`. On a `unique_fd`: `bind(fd, addr)`, `connect(fd, addr)`, `listen(fd, backlog)`, `peer_address(fd)`, `local_address(fd)`, `set_nonblocking(fd, on)`, `set_timeout(fd, recv, send)` (`std::chrono::milliseconds`), `set_reuse_address(fd, on)`, `socket_error(fd)` (`SO_ERROR`, for a nonblocking connect); `send` and `write` take a `std::string_view`, `std::string`, `std::vector<char>` or a string literal, `recv` and `read` a `std::string &` or `std::vector<char> &` (from C++20 also a `std::span`), all returning `result<std::size_t>` and retrying on `EINTR` (a nonblocking call with nothing to do is `resource_unavailable_try_again`). `safe::poll(entries, timeout)` takes a `std::vector` or `std::array` (or `std::span`) of `safe::pollfd_entry(fd, events)` and returns each entry's `revents`; `safe::ignore_sigpipe()` | `close(int)` is refused: a descriptor number outlives its close in every copy, and the next `open` reuses it. A `pollfd_entry` borrows its `unique_fd`, so moving or ending the descriptor while an entry is still polled is refused. A `unique_fd` may move to another thread |
| `<safe/net.hpp>` (POSIX) | `safe::resolve(host, port)` returns `result<std::vector<safe::address>>` | `getaddrinfo` hands back a linked list of raw pointers to free with `freeaddrinfo`; the header walks it |
| `<safe/parse.hpp>` | `safe::parse<T>(std::string_view)` for integers and floating point returns `result<T>`; `"12abc"`, `" 1"` and `""` are `invalid_argument`, too big is `result_out_of_range` (compare `error()` with a `std::errc`) | `std::stoi` throws and stops at the first bad character (`"12abc"` is 12); `std::from_chars` takes a pointer range checked code cannot form |
| `<safe/guarded.hpp>` | `safe::guarded<T>`: a mutex that owns its data (Rust's `Mutex<T>`). `lock()` returns a `safe::guard<T>`; `get()` or `*` on the guard gives the `T &` | A monitor class has to be written per type; this one holds any `T` |
| `<safe/synchronized.hpp>` | `safe::synchronized<T>`: a reader-writer lock that owns its data (Rust's `RwLock<T>`). `read()` returns a guard giving `const T &`, `write()` one giving `T &` | `std::shared_mutex` is refused: a method could write a field under the reader lock |

A TCP echo with no descriptor number, pointer or length in it:

```cpp
auto server = safe::socket(AF_INET, SOCK_STREAM).value();
safe::bind(server, safe::address::parse("127.0.0.1", 0).value()).value();
safe::listen(server).value();
auto [conn, peer] = safe::accept(server).value();
std::vector<char> buf(4096);
if (auto n = safe::recv(conn, buf); n && *n > 0) {
  buf.resize(*n);
  safe::send(conn, buf).value();
}
```

`poll` takes the entries by const reference and returns their `revents`: a container of entries that borrow their
descriptors may not be passed to be changed.


`guarded<T>` is checked with the lifetime machinery already described, and no callback is needed:

- A guard has a lifetime parameter bound to the guarded (`lock()` is lifetimebound), so it may not outlive it:
  destroying the guarded, or returning a guard of a local one, is refused.
- The guard is also an owner class: a reference from `get()` borrows the guard only, so it may not be used after the
  guard is gone and the lock released. A write through it ends the other references from that guard (as for a
  container), not the guard's own borrow.
- As for `std::unique_lock`, the guard's destructor counts as a use of its borrow (freeing the guarded while a guard
  lives is refused), and a field holding a guard is refused.
- A guard cannot be copied or moved, and it holds a pointer, so it never reaches another thread.
- `safecxx-std.apinotes` marks `guarded` sync, which holds only when `T` may move between threads: share it as
  `std::shared_ptr<safe::guarded<T>>` (`lock()` is const). `guarded<std::function<...>>` cannot be shared.
- A thread that locks a guarded it already holds stops (a `std::mutex` locked twice by one thread is undefined).

```cpp
auto total = std::make_shared<safe::guarded<long>>(0L);
std::jthread t([total] {
  auto l = total->lock();
  l.get() += 1;
});
```

`safe::synchronized<T>` has the same guard rules, with two guards: `read()` gives only `const T &`, `write()` gives `T &`.
It has no API notes entry: share it as `std::shared_ptr<const safe::synchronized<T>>`, which the checker accepts when a
const `T` hands out nothing writable (a `const std::unique_ptr<int>` still gives `int &`, so
`synchronized<std::unique_ptr<int>>` cannot be shared). A thread that locks one it already holds, in either mode, stops.

A class in a system header is a monitor only if it says so in API notes: a `std::mutex` field there is not checked
against the monitor rules.

## ABI

Safe C++ builds with libc++'s bounded iterators, which carry the range they belong to, so `*(v.begin() + 100)` stops
the program instead of reading past the end. That makes a standard iterator larger than in a plain libc++ build.
Functions that take or return iterators are named differently, so a mismatch is a link error. A struct holding an
iterator, from a header shared by a Safe C++ file and a plain file, has a different size in each, with no error: build
code that passes such structs between the two with the same bounded-iterator settings (`_LIBCPP_ABI_BOUNDED_ITERATORS`
and its `_IN_OPTIONAL`, `_IN_STD_ARRAY`, `_IN_STRING` and `_IN_VECTOR` forms, which `-fsafe-cxx` defines). Containers,
`std::string` and other types without iterator members are unaffected.

Plain files do not need libc++'s hardening mode. libc++ puts the mode in the names of its inline functions, so a plain
file's unchecked copy of `vector::operator[]` never replaces the checked one a Safe C++ file calls. Turning hardening on
in plain files only adds checks to code that is not checked anyway: in the RE2 port it made the unchecked NFA 1.47
times slower than upstream; without it, 1.04.

## Escape hatch

Put `__unsafe` before a function to stop checking its body. Its signature is still checked: callers see the same rules,
and a returned reference, pointer or view must name its source with `[[clang::lifetimebound]]` (a function with no
object and only scalar parameters that returns a pointer or reference to const needs none: it returns a static
or new memory, and must not change it on a later call). Use it for what the
rules cannot express, and keep these functions small. The two ports below needed 4 each.

`#pragma clang diagnostic` cannot lower a diagnostic in a Safe C++ file, except clang's stock dangling warnings
(`-Wdangling` and its parts, `-Wreturn-stack-address`): they misread views (an iterator of a temporary `std::span`
points into the viewed storage) and decide nothing. The borrow checker's own errors stay.

A view class's constructor cannot be `__unsafe`: its initializer list is what the view borrows, so it stays checked.
Move the unchecked work into an `__unsafe` helper called from the initializer list (`n_(length(s))`).

`__unsafe` must appear on the first declaration (a later declaration or definition may repeat it), since callers are
checked against that one; written only on a later one it is an error, for a template or a member of a class template
too. It covers the function it marks: a lambda
written inside an `__unsafe` function is part of that trusted body, but an explicit specialization of an `__unsafe`
template is a function of its own, checked unless it is marked `__unsafe` itself.

### Trusted classes

**Experimental.** Blind red-team rounds against trusted classes still find holes (round 17: 46 programs, all but
one now refused); each is fixed forward and added as a test. Code that uses no `class __unsafe` is not affected.

`class __unsafe Foo { ... };` marks a **trusted class**. It may hold what a checked class may not, and checked code
uses it as an opaque view of everything it was built from. The rules below are numbered so a review can cite them.

**What is a trusted class**

- T1. A class whose first declaration says `__unsafe`; a class nested in one; and a class made from an `__unsafe`
  class template. An explicit specialization of an `__unsafe` template is checked unless it says `__unsafe` itself.
  `__unsafe` written only on a later declaration is an error. Lambdas and `std` classes are never trusted.
- T2. Its fields may be raw pointers (owning or not), references, views, iterators, `mutable`, or union members.
  Only these declarations are let through: no code is unchecked because of them.

**Its own code**

- T3. A member is checked like any function unless it is marked `__unsafe` itself. Friends defined inside the class
  count as its code for T4 and T6.
- T4. A checked member may not name a **raw field**: a field holding a pointer, reference, view or iterator, a
  `mutable` field, a union member, or a static member that is not a constant of plain type. Reading, writing,
  passing, comparing it, and setting it in a checked constructor's initializer list are refused. Other fields
  (`std::string`, `std::vector<int>`, `int`, owners) are used freely, under the usual field rules (a scalar field
  needs a default). So is a `std::unique_ptr<T>` or `std::vector<T>` of a trusted class `T` (with the library's
  deleter or allocator), through `this` only, as a local of that type would be: what its objects are given must
  outlive the object, and must not point into it. A `std::vector` of trusted objects that may store a borrow and
  have a destructor (T14) stays raw; mark the element class `[[gsl::Owner]]` if it stores none.
- T5. Inside a checked member, a call on `*this` or passing `*this` follows T8 to T12 like any outside call: what a
  member gives the object must outlive it, so a local may not escape into `*this`.
- T6. What the author vouches for, and the only code to audit, is the `__unsafe` members and the copy, move,
  assignment and destructor of a class with raw fields (written or implicit; an implicit copy of a raw pointer is
  the class's choice). Each of them must keep three promises:
  (a) a result never borrows anything but the object, what the object borrows, and the arguments;
  (b) a const member changes nothing checked code can see: not the object, not what it borrows;
  (c) the memory behind the raw fields stays valid for as long as T8 to T13 say it is borrowed.
  A copy or move constructor also promises (d): the new object borrows what the source borrows, never the source
  object itself (it keeps no `&other`). Copies are everywhere, so the checker does not make them borrow the source.
  A by-value parameter is a local of the member: (a) counts it as an argument only for what T9 lets it lend. Storing
  a borrow of its own state in the object (`p_ = s.data()` for a `std::string s`, `&o` for any `o`) breaks (a).

**Bases**

- T7. Every base of a trusted class must be a trusted class: direct, virtual, CRTP and template bases; a dependent
  base is checked when the template is instantiated. A checked class may not derive from a trusted class. A `std`
  base is refused. (A checked base would drop what the object borrows on a conversion to it, and would let outside
  code reach the object's state through the base's public fields and members.) Hold such a type as a field instead.

**What checked code may do with an object of it**

- T8. Name no field of it, raw or not. Only the class's own code (T3) and nested and derived trusted classes can.
- T9. Every call to a member, from outside or from a checked member, is taken at its worst. The result, and any
  object the call builds or returns, may borrow the object, anything the object borrows, and anything any argument
  can lend, at any depth. A constructed object borrows everything its constructor was given that can hold a borrow.
  A braced list (`std::initializer_list`) lends its backing array, which ends with the full-expression, so
  `Foo f{1, 2, 3}` borrows a temporary. A `std::initializer_list` object is a view of that array: a copy of it, a
  by-value parameter, a variable, and one the library passes on (`emplace`, `std::in_place`, `make_optional`) all lend it.
  Built by the library from an object of the class (`emplace`, `emplace_back`,
  `std::make_unique`, `std::make_shared`, `std::in_place`), the new object may also borrow that object, as a direct
  construction may, unless it is a copy or move (T6 d).
  A number, enum or other scalar handed to such a build (`v.emplace_back(3)`, `std::make_unique<Own>(3)`) lends nothing
  unless a constructor of the class could take it by reference.
  A by-value parameter is a copy that dies when the member returns. If its type can lend its own state through a
  call the member makes on it (a lambda or functor with by-value state, a `std::function`, an object with a method
  that gives a borrow to a non-const reference or pointer argument or returns one), the object and the result
  borrow that copy, so neither may be used after the call: `b.each([t](SRef& e) { e = SRef(t); })` then `b.first()`
  is refused, as it is for the standard algorithms. A standard owner taken by value (`std::string`,
  `std::vector`, `std::optional`, `std::unique_ptr`) does not count: what its accessors return is its own storage,
  which dies with the parameter, so keeping it breaks T6 (a) as `p_ = s.data()` does.
  A result of `std::for_each` (the callable it hands back) or of a fold (`accumulate`, `reduce`, `transform_reduce`,
  `inner_product`, `ranges::fold_left` and the like) that holds an object of the class is refused: the callable or
  operation may have kept a borrow of an element there. Keep the state in a variable a lambda captures by reference.
- T10. A non-const call ends borrows into the object and into what it borrows. A const call ends nothing.
  A destructor, copy, move or assignment the class writes (or a field's) is a non-const call on every object it
  touches, the source of a copy included, even a const one: `Foo b = a`, `push_back(a)` and `std::optional<Foo>(a)` end
  borrows into what `a` borrows. So does any library call that may destroy, copy, move or assign the objects held by
  a container, `std::optional` or smart pointer (`clear`, `erase`, `pop_back`, `reset`, `= std::nullopt`, `= nullptr`,
  assignment, a copy of the container, the reallocation in `push_back`): it ends borrows into what every element
  borrows. Const members, element accessors and `swap` of a `vector`, `deque`, `unique_ptr` or `shared_ptr` end
  nothing.
- T11. An object taken by non-const reference (a parameter of any function or constructor, or the object of a
  non-const member) may come back borrowing anything the call could lend. Through a base (`d.Reset(s)` for an
  inherited member, `d` passed for a `Base&`) the borrows go to the derived object `d`. Assignment, the class's own
  or that of a container or `std::optional` of such objects, adds what the source borrows without ending the old
  borrows; `o = std::nullopt` and `o.reset()` end them.
- T12. A call that can give the object borrows (T11, constructor calls included: `Setter x(r, s)`) must name the
  object where the checker can record them: its variable, a reference parameter, `*this` in the class's own code,
  or an element through its container's variable (`v[i]`, `v.front()`, `*o`, `o.value()`, `u->f()`). Through a
  local reference (`Foo& r = x; r = ...`, `for (Foo& e : v)`) it is refused.
- T13. Two arguments of one call, the object included, may overlap only if both are const references
  (`f(b, b)`, `b.g(b)`). The object counts as itself and as what it borrows: `h.extend(v)` is refused when `h`
  may hold a borrow of `v`, through `o->`, `u->` and a base or virtual member too.
- T14. Its destructor may use and change what it borrows (T10): the object, and any container or `std::unique_ptr`
  holding it, may not outlive those borrows. A virtual destructor counts as written even when it is `= default`:
  through `std::unique_ptr<Base>` it may be a derived class's destructor that runs.
  A local that holds one (directly or in such a container) may only borrow variables declared before it, even if
  the normal path ends the borrow first (`w.reset()`): an exception leaving the scope destroys the locals in reverse
  order and skips that cleanup. This is Rust's drop check.
  Two shapes the drop check cannot order are refused when the class can store a borrow (a field, a base's field or
  a field's field is a pointer, reference, view or iterator, however a borrow gets into it; a class marked
  `[[gsl::Owner]]` promises, as part of its audited contract, that its pointers are storage it owns): a by-value
  parameter holding one, which the caller destroys after
  the callee's locals (take it by reference), and a container of several that can store a writable borrow, where
  destroying, `clear()` or `pop_*` runs one element's destructor while another still borrows what it frees (use
  one `std::optional` or `std::unique_ptr` per object).
- T15. No raw pointer to it in checked code (`p.get()`, a member returning one, `delete`). Hold it by value, by
  reference, in `std::unique_ptr` or `std::shared_ptr`, or in a container; `p->f()` on a smart pointer is allowed.
  The container is one of the containers of views (`vector`, `deque`, `array`, `optional`): a `std::map` of it, or a
  container of smart pointers to it, is refused, since the checker follows one level of elements and does not model a
  map's members.
- T16. A checked class may not hold one as a field. A checked template instantiated with it is checked under these
  rules at that instantiation.
- T17. It is never sent to or shared with a thread (not even as `std::shared_ptr<const T>`), and is never a monitor.
- T18. Braces that set its fields (aggregate initialization) and structured bindings of it are refused.

The audit list is the `__unsafe` members (T6), as with `__unsafe` functions, not whole classes. A checked member of
a trusted class is proven like any other function.

Promises that are easy to break by accident, for class authors:

- An owning raw pointer with a written destructor but no written copy gets an implicit copy that copies the pointer,
  and both objects free it. This is now enforced: a trusted class with a raw pointer field and a written destructor
  must declare its copy constructor, copy assignment, move constructor and move assignment (written, `= default` for
  a pointer that does not own, or `= delete`).
- A raw field that points into another field (`p_ = d_.data()`) is invalidated by any member that changes that
  field, checked members included: a checked `add()` that resizes `d_` leaves `p_` dangling for the next `__unsafe`
  read. The audit then covers every member that writes a field a raw field points into; prefer an index to a
  pointer.
## Evidence so far

| | json11 | argparse |
|---|---|---|
| Size | about 1,000 lines | about 2,700 lines |
| Lines changed | 4.3% | 25% |
| `__unsafe` functions | 4 | 4 |
| Behaviour | its own tests pass | identical output on 43 command lines |
| Port notes | [PORT.md](../clang/utils/safe-cxx/ports/json11/PORT.md) | [PORT.md](../clang/utils/safe-cxx/ports/argparse/PORT.md) |

The argparse port turned up 172 real hazards in upstream argparse. Examples:

- `store_into` keeps a reference to the caller's variable.
- Mutually exclusive groups are returned by reference into a vector that the next group reallocates.
- Views dangle after `set_prefix_chars`.

Its false positives are being fixed one class at a time.

How it is tested:

- **The spike gate** (`clang/utils/safe-cxx/spike/run.sh`): more than 900 programs that must be refused, accepted, or
  stopped at run time. The ports must also keep compiling.
- **An API generator** (`clang/utils/safe-cxx/gen`): about 4,800 programs per run, covering the library.
- **A Lean model** of the core borrow rules ([safe-c-lean/SafeCxx](../safe-c-lean/SafeCxx)).
- **Blind attack rounds**: each round writes programs meant to get a memory error or race past the checker, judged
  against ASan and TSan (`clang/utils/safe-cxx/holes/judge.sh`, `race-judge.sh`). Every hole found has been closed. Most
  new holes come from rules recently relaxed to cut false positives, so each relaxation gets its own round.

## Reporting

For a hole: the smallest program that the checker accepts and that ASan, UBSan or TSan reports when built with plain
`clang++`. Running `judge.sh hole.cpp` checks both halves.

For a false positive: the smallest program, the error text, and why it is safe. Say what you had to write instead. A
false positive with an easy rewrite counts as a style cost; one that forces `__unsafe` matters most.
