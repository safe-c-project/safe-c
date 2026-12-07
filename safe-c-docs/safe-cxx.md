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

For x64 Windows, use the `safecxx-windows-x64` artifact from the **Safe C++ Windows** workflow.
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
(hardened libc++), a listed C function at global scope, or a class its author marked `[[gsl::Owner]]`. Including a
header through `-isystem` does not by itself make its classes or functions callable.
A checked file may call a function whose body is in another file only if that body was also compiled with
`-fsafe-cxx`, or its declaration is `__unsafe` (its author vouches for it). Otherwise the link fails with an undefined
`__safecxx_defined_without_safe_cxx.<name>` symbol naming the function. Not yet covered: a virtual call on a class whose
methods are defined in an unchecked file goes through its vtable and is not checked at link time.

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
  refused.

Bounds are checked at run time by hardened libc++, and a failed check stops the program at once. Signed integer
overflow, division by zero and a shift by too much stop the program too; unsigned arithmetic wraps, as in standard C++.
Reading a local before it is written, falling off the end of a non-void function, and an operation the compiler can see
is undefined (dividing by a constant zero, shifting by a constant too large, dereferencing a null constant) are errors;
in an `__unsafe` function they stay warnings.

## What is refused, and what to write instead

| Refused | Write instead |
|---|---|
| `new`, `delete`, raw memory functions | `std::make_unique`, `std::make_shared`, a container |
| `reinterpret_cast`, `const_cast`, C casts, `static_cast` down a hierarchy (except a socket address, below) | `dynamic_cast`, `std::bit_cast` on plain data |
| Pointer arithmetic, `&x`, indexing a raw pointer or C array (except reading a const table, and the socket and argv forms, below) | references, `std::array`, `std::vector`, `std::span` |
| Unions, `mutable` | `std::variant`; const methods that change nothing |
| A field that holds a borrow; a container of references or iterators (`optional<int&>`), a map or set of views, or a container of containers of views | an owning type, a view class, or one of the containers of views below |
| A lambda that captures by reference and can outlive the call | capture by value, pass it to a standard algorithm, or keep it in a local that is only called |
| Changing an object through `std::shared_ptr<T>` | `std::shared_ptr<const T>`, or a single owner |
| Stepping a map, set, list or deque iterator by hand | `at()`, `contains()`, range-for, a standard algorithm |
| An iterator range other than `X.begin(), X.end()` | the `std::ranges` form with the whole container, or `std::span(v).subspan(i, n)` |
| A class of our own given to a library function (`std::ranges::sort(s)`), unless each of its `begin`, `end`, `size`, `data` (and `c`, `r`, `s` forms, `empty`) is `return v_.begin();` on one standard container field, with no base, friend or free function of those names | pass the container member it ranges over |
| `*p` or `p->` on a local `std::unique_ptr`, `std::shared_ptr` or `std::optional` that may be null, or a local `std::expected` that may hold an error (one from a call, `std::unexpected`, or an unchecked copy) | check it first (`if (e)`, `if (!e) return ...;`, `e.has_value()`), or `e.value()`, which throws on an error |
| Mutable globals and statics, except a `thread_local` number or enum defined in the file; C varargs, coroutines, `std::exit` | a parameter, a variadic template, returning from `main` or `std::_Exit` |
| Changing `argv`, `argc` or `argv[i]`, calling `main` | copy what you need into a `std::string` or a local variable |
| A raw pointer and a length given to a library function (`read(fd, p, n)`), except `x.data(), x.size()` of one buffer (below) | a container's `data()` and `size()` in the same call |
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

**Raw bytes.** A function that takes a pointer and a length (`read`, `write`, `recv`, `send`, a stream's `read`,
`write`, `readsome`, `get`, `getline`) accepts exactly `x.data(), x.size()` of one `std::vector`, `std::array`,
`std::string` or `std::span` variable `x` of bytes (`char`, `unsigned char`, `std::byte`), when no other argument has
a side effect or names `x`. A different length, another buffer's `size()`, or a pointer kept from an earlier `data()`
is refused.

```cpp
std::vector<char> buf(4096);
ssize_t n = recv(fd, buf.data(), buf.size(), 0);
```

**Sockets.** `socket`, `listen`, `accept(fd, nullptr, nullptr)`, `close`, `shutdown`, `htons`, `htonl`, `ntohs`,
`ntohl`, and three address shapes on a named variable: `setsockopt(fd, level, opt, &one, sizeof one)` with an integer
`one`; `bind` or `connect` with `reinterpret_cast<sockaddr *>(&addr), sizeof addr` where `addr` is a `sockaddr_in`,
`sockaddr_in6`, `sockaddr_un` or `sockaddr_storage`; and `inet_pton(AF_INET, s, &addr.sin_addr)` (AF_INET6 needs a
16-byte destination). `FILE *` and `fopen` stay refused; use the streams.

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
transform, `std::ranges::transform(s, s.begin(), f)` or `std::transform(s.begin(), s.end(), s.begin(), f)` with the
same `std::string`, `std::vector`, `std::array` or `std::deque` variable: each result goes over the element it was
computed from. The transform still counts as assigning every element, so views into the elements end. Any other
output (`s.begin() + 1`, another container, a binary transform) is refused.

### Lambdas

- A lambda passed straight to a standard algorithm or `std::ranges` algorithm may capture by reference, but it may only
  read what it captures (scalars excepted).
- A lambda kept in a local variable may capture locals by reference and change them, as long as the variable is only
  called or handed to an algorithm. The checker treats each call as a write through every capture. Such a lambda may
  also capture `this` in a const method and const reference parameters, which it can only read.

### View classes

A class marked `[[gsl::Pointer]]` may hold references, views and iterators. The checker tracks it the way it tracks a
`string_view`: the view may not outlive what it refers to, and changing that object ends the view. A view class has no
destructor and no assignment operator, except `operator=` from a value that holds no borrow (an output iterator's
`*it = c`), which is an ordinary method: it cannot change what the view borrows. It may hold another view class as a field (one without lifetime parameters); the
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
- A raw pointer from any of its methods is refused (`*v.end()`, `v.find(x)`, `v.data()`): it may point one past the last
  element. A range-for loop over the container is allowed even when `begin()` returns `T*`, since the loop stops at
  `end()` and the container cannot change during it. Use range-for, an index, or a method that returns a reference.
- Fields, private bases and member pointers stay out of reach, and an explicit specialization of a member is refused.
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
  - A condition variable wait may appear only at the start of a locked method.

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

## ABI

Safe C++ builds with libc++'s bounded iterators, which carry the range they belong to, so `*(v.begin() + 100)` stops
the program instead of reading past the end. That makes a standard iterator larger than in a plain libc++ build.
Functions that take or return iterators are named differently, so a mismatch is a link error. A struct holding an
iterator, from a header shared by a Safe C++ file and a plain file, has a different size in each, with no error: build
code that passes such structs between the two with the same libc++ settings. Containers, `std::string` and other
types without iterator members are unaffected.

## Escape hatch

Put `__unsafe` before a function to stop checking its body. Its signature is still checked: callers see the same rules,
and a returned reference, pointer or view must name its source with `[[clang::lifetimebound]]`. Use it for what the
rules cannot express, and keep these functions small. The two ports below needed 4 each.

`#pragma clang diagnostic` cannot lower a diagnostic in a Safe C++ file, except clang's stock dangling warnings
(`-Wdangling` and its parts, `-Wreturn-stack-address`): they misread views (an iterator of a temporary `std::span`
points into the viewed storage) and decide nothing. The borrow checker's own errors stay.

A view class's constructor cannot be `__unsafe`: its initializer list is what the view borrows, so it stays checked.
Move the unchecked work into an `__unsafe` helper called from the initializer list (`n_(length(s))`).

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
