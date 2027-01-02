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
        SafeCXXKind: view     # it borrows, like std::string_view; use owner for a container
```

A free function goes under `Functions`, with `TrustedInterface: true`:

```yaml
    Functions:
      - Name: multiply_integers
        TrustedInterface: true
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
class's methods are trusted as written, so annotate a class `view` or `owner` only if it really behaves like
`std::span` or `std::vector`.

## The standard library

The standard library doesn't follow a single convention. Some iterator pairs must come from one container, a returned
reference is tied to only some arguments, and `map::insert(hint, value)` needs a hint from that same map. Safe C++
handles each kind without annotations in your code. Which standard library calls may free or move memory is built into
the compiler, as Rust's standard library declares it with `&mut self`. Facts about other libraries' types, such as which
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

## Your own containers

A container library of your own is trusted the way libc++ is when it is included as a system header (`-isystem`).
Annotate each container `[[gsl::Owner]]`; nothing else changes in the library. Its own code (raw storage, destructor, copies,
`swap`) is not checked, as with `std::vector`. This works without any C++ standard library (`-nostdinc++`).
The code that uses it is:

- A method that returns a reference or view borrows the object (`int &r = v[0];`), shared if the method is const. A free
  function of the library that takes the container borrows from it.
- A non-const call invalidates borrows into the container, except a method with a const twin of the same name and parameters
  (`operator[]`, `front`, `begin`), which only hands out what is inside. `begin()` and `end()` count as such
  methods without a twin: a range-for loop already relies on them not moving the elements. Two references from `v[0]` and `v[1]` are fine.
- A raw pointer from any of its methods (or a view class's) is refused (`*v.end()`, `v.find(x)`, `v.data()`): it may point one past the last
  element. A range-for loop over the container is allowed even when `begin()` returns `T*`, since the loop stops at
  `end()` and the container cannot change during it. Use range-for, an index, or a method that returns a reference.
- Fields, private bases and member pointers stay out of reach, and an explicit specialization of a member is refused.
  A private base's method that the container re-exports with `using Base::m;` is the container's own method.
- A free function of the library that takes a raw pointer (`sort(a.begin(), b.end())`) stays refused.
- Such a container is not given to a thread: the library may share an allocator between threads.

The library answers for its own code: a method with a const twin must not move the elements, and indexing must check
its bounds.

## API notes for a library

Which library classes threads may share is not written into the compiler: it comes from `safecxx-std.apinotes`, an
[API notes](https://clang.llvm.org/docs/APINotes.html) file installed next to the compiler's headers and loaded under
`-fsafe-cxx`. Its `ThreadAccess` key declares `std::function` and `std::any` as `one_thread` (never moving between threads),
`std::shared_ptr` and `std::weak_ptr` as `shared_owner` (movable only when what they share is shareable), and
`std::atomic` as `shareable`. Each entry is
trusted input, reviewed like an `__unsafe` member. Another library can state the same for its classes in its own API
notes; writing `[[clang::thread_access]]` in checked code is refused. A `shareable` entry claims that every non-const member is safe while other threads, or the caller, hold borrows of the object (no assignment or move that replaces or empties what a guard points into, no member that frees what another member handed out). That is what lets a coroutine take `T&` to such a class: the caller cannot see the writes the coroutine makes at a later resume, and the claim says none of them ends a borrow it holds. Only an API notes entry on the class itself counts, not one on a base, not an attribute in source, not a class inferred to be a monitor.

The same file can say what a library class is, with the `SafeCXXKind` key: `owner` (it owns what it holds, like
`std::vector`) or `view` (it borrows, like `std::string_view`), as if `[[gsl::Owner]]` or `[[clang::lifetime_params(a)]]` were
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

On an owner's methods, the `SafeCXXEffect` key says what a call does to the elements: `reads` (it hands out or reads
elements, like `at` or `begin`: a borrow of the object survives it), `keeps-elements` (it adds or relinks elements and
moves none, like `std::list::push_back`: a reference to an element survives it, an iterator does not) or `invalidates`.
A non-const method without an entry invalidates every borrow into the object, and the error names it: "no notes for
'mylib::Vec::resize', so the checker assumes it may move or free what 'v' holds". `safecxx-std.apinotes` states these
for the std containers and iterators, and is the only place the compiler learns them for std: a std member without
entry gets the worst case. A library states them for its own classes in its own API notes, with the same keys and the
same meaning; only a note on a method in a system header counts. Writing `[[clang::safe_cxx_effect]]` in checked code
is refused. A library's own iterator class is not yet tracked like a std iterator, so `it = v.erase(it)` on one is
still refused: loop over indexes, or keep the elements in a std container. A raw pointer from an owner's method stays
refused whatever the notes say.

```yaml
      - Name: Vec
        SafeCXXKind: owner
        Methods:
          - Name: get
            SafeCXXEffect: reads
          - Name: grow
            SafeCXXEffect: invalidates
```

Two more keys, read only from `safecxx-std.apinotes`, cover the rest of the standard library. `SafeCXXMember` on a
std method without `SafeCXXEffect` is `allowed` (checked code may call it; it changes the object unless it is const)
or `banned`. Checked code that calls a std member by name with neither is refused. `SafeCXXOwns` on a std class is
`true` when the class doesn't hold a reference into anything it was built from (its constructors copy or move in); it then
holds a borrow only through its type arguments, so `std::vector<std::string_view>` does. `false` says the class holds
one. A std class with neither note is taken to hold a borrow, unless it doesn't have any data (a comparator, a tag) or is
a view or an iterator. `SafeCXXKind: immutable_view` is a view of an object nobody changes once it is built:
`std::error_code` is one, of its category. It may not outlive a local category, but a function may return one tied to
no argument (a code from `std::generic_category()`); one returned by a function without a visible body borrows every
argument whose type may reach a category at any depth (`std::vector<Cat>`, `std::any`), but not a socket or a string;
and `std::expected<T, std::error_code>` is tracked as a container
of it, as `std::optional<std::string_view>` is.

A class that is neither a container nor a view (an event, an executor) is `TrustedInterface: true`: checked code may
call its methods, it doesn't promise anything about elements, and its own fields count as not holding borrows. A lock class in a
library that already carries Clang's Thread Safety Analysis `capability("...")` attribute counts as one without a
note. On a free function, `TrustedInterface: true` vouches for it where its parameters do not (one taking a
`std::vector` of the library's tasks). To keep a function or method from checked code while the library's own
templates still call it, annotate it with Clang's `UnsafeBufferUsage: true` (`[[clang::unsafe_buffer_usage]]`); checked
code that calls it is refused. A library may write the same in its own header as
`[[clang::trusted_interface]]` on the class or function, or `[[clang::unsafe_buffer_usage]]` on the function;
`trusted_interface` in checked code is refused.

| API notes | Attribute in the header | Meaning |
|---|---|---|
| `SafeCXXKind: owner` | `[[gsl::Owner]]` | a container |
| `SafeCXXKind: view` | `[[clang::lifetime_params(a)]]` | a view |
| `TrustedInterface: true` on a class | `[[clang::trusted_interface]]`, or `capability("...")` on a lock | a plain library class |
| `TrustedInterface: true` on a function | `[[clang::trusted_interface]]` | vouched for checked code |
| `UnsafeBufferUsage: true` | `[[clang::unsafe_buffer_usage]]` | refused in checked code |

A library function or constructor whose declaration doesn't state lifetimes, given an argument that may hold a borrow (a
reference, a view, or a library class such as a task whose frame borrows), and returning a library class or one that
holds a view, is taken to keep every such argument: its result borrows them, and a method's result borrows the object
too; a std result that holds such a class (`std::unique_ptr<task>`, `std::optional<awaitable>`) counts as one. A temporary passed by rvalue reference is moved in, so the result takes only what it borrows; a named object passed by rvalue reference (`std::move(t)`) may be kept by reference, so the result borrows it too. `Lifetimebound` in
the notes, `[[clang::lifetimebound]]` or `[[clang::lifetimes]]` say exactly what it keeps instead. Because the borrow
checker cannot follow a construction inside `std::make_unique`, `std::make_shared` or `emplace`, a library class with
such a constructor may be built there only from no arguments.

```yaml
      - Name: thread_pool
        TrustedInterface: true
        ThreadAccess: shareable
      - Name: task
        SafeCXXKind: owner
        Methods:
          - Name: resume
            UnsafeBufferUsage: true
```

## Files, arguments, environment and networking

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
`rename`, `copy_file`, `temp_directory_path`, with or without a `std::error_code&`. `path` also has its other parts
(`root_path()`, `relative_path()` ...), the `has_` queries, `is_absolute()`, `is_relative()`, `lexically_normal()`,
`lexically_relative()`, `lexically_proximate()`, the `generic_` and wide strings, and `compare` with a path, a string or
a `std::string_view` (with a C string it is refused, since a null one is not checked). `is_block_file`,
`is_character_file`, `is_fifo`, `is_socket`, `is_other` and `hard_link_count` take a path, or are asked of a
`directory_entry`, which also has `last_write_time()`. `status_known`, `equivalent` and `space` are allowed;
`current_path` only reads the working directory, and setting it is refused. A `directory_iterator` or
`recursive_directory_iterator` is used only as a range-for range; anything else (`++it`, `*it`, a copy) is refused,
since `++` overwrites the entry `*it` refers to and `*it` at the end is not checked. A view of an entry may not
outlive its loop iteration.

```cpp
for (const auto &e : std::filesystem::directory_iterator(dir))
  names.push_back(e.path().filename().string());
```

**Sockets and descriptors.** In checked code, POSIX I/O can't take a raw pointer. Use the
[safe-cxx-std](#support-headers-safe-cxx-std) wrappers (`safe::send(fd, buf)`, `safe::bind(fd, addr)`,
`safe::poll(entries, timeout)` ...): they take a `safe::unique_fd`, a buffer and a `safe::address`, so no
pointer or length appears in checked code. A pointer given to `send`, `recv`, `read`, `write`, `poll`, `bind`,
`connect`, `accept`, `setsockopt`, `getsockopt`, `getpeername`, `getsockname`, `inet_pton` or `inet_ntop` is refused,
and the error names the wrapper:

```cpp
std::vector<char> buf(4096);
ssize_t n = recv(fd, buf.data(), buf.size(), 0);
// error: raw pointer passed to 'recv'; it reads or writes through the pointer with no bounds check [SCX0029]
// note: use safe::recv from <safe/fd.hpp> instead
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

## Locales

`std::locale::classic()`, a `std::locale` built from another locale or from a `std::string` name, copying, comparing
and naming one (`name()`), and `imbue` on a stream the code owns are allowed. `std::locale::global` is refused: it
changes the default locale every thread reads. Facets are refused: `use_facet` returns a reference into a locale that
can go first, and a locale built from a facet pointer deletes the facet.

## Support headers: safe-cxx-std

For a few things real programs need, the standard library offers only a raw int or a raw pointer. The headers in
[safe-cxx-std](../safe-cxx-std) wrap them, so the code that uses them stays checked. They are plain C++17 (they build
with any clang++ or g++ at C++17, 20 or 23), and `safec++` passes their directory as `-isystem`, so their bodies are trusted like the
standard library's and need review like an `__unsafe` member. Checked code may call only what they vouch for: a method
of a `[[gsl::Owner]]` class, and a function annotated `__unsafe` where it is declared (an `__unsafe` declaration in a
system header counts as vouched, as it does in a checked file). Results are `safe::result<T>`: under C++23 an alias of
`std::expected<T, std::error_code>`, before it a class with the same subset of its API, so the same code builds at
every standard. `-fsafe-cxx` accepts `-std=c++17` and later.

| Header | What | Why |
|---|---|---|
| `<safe/result.hpp>` | `safe::result<T>`: `explicit operator bool`, `has_value()`, `*r`, `r->`, `value()` (throws `std::system_error`), `error()` (a `std::error_code`), `value_or(v)`; made from a `T` or from `safe::fail(ec)` / `safe::fail(std::errc)`. `result<void>` for calls that don't return anything | `std::expected` is C++23 only. `*r` and `r->` on a local that may hold an error are refused as for `std::expected`; before C++23 they also stop the program on an error (an unchecked temporary), as hardened libc++ does |
| `<safe/address.hpp>` (POSIX) | `safe::address`: a `sockaddr_storage` and its length, by value. `address::parse(ip, port)` for numeric IPv4 and IPv6 (anything else is `invalid_argument`), `to_string()` (`"127.0.0.1:80"`, `"[::1]:80"`), `family()`, `port()`, `==` | The socket calls take a `sockaddr *` and a length that must agree; the address keeps them together and only the headers pass them to the kernel |
| `<safe/fd.hpp>` (POSIX) | `safe::unique_fd`: owns a descriptor, move-only, closes it once in its destructor; `reset()`, `release()`, and `get()` for a C call no wrapper covers (a `const int &` that borrows the object). Made only by `safe::socket(domain, type)`, `safe::open(path, flags)` and `safe::accept(listener)`, which returns `result<std::pair<unique_fd, address>>`. On a `unique_fd`: `bind(fd, addr)`, `connect(fd, addr)`, `listen(fd, backlog)`, `peer_address(fd)`, `local_address(fd)`, `set_nonblocking(fd, on)`, `set_timeout(fd, recv, send)` (`std::chrono::milliseconds`), `set_reuse_address(fd, on)`, `socket_error(fd)` (`SO_ERROR`, for a nonblocking connect); `send` and `write` take a `std::string_view`, `std::string`, `std::vector<char>` or a string literal, `recv` and `read` a `std::string &` or `std::vector<char> &` (from C++20 also a `std::span`), all returning `result<std::size_t>` and retrying on `EINTR` (a nonblocking call without anything to do is `resource_unavailable_try_again`). `safe::poll(entries, timeout)` takes a `std::vector` or `std::array` (or `std::span`) of `safe::pollfd_entry(fd, events)` and returns each entry's `revents`; `safe::ignore_sigpipe()` | `close(int)` is refused: a descriptor number outlives its close in every copy, and the next `open` reuses it. A `pollfd_entry` borrows its `unique_fd`, so moving or ending the descriptor while an entry is still polled is refused. A `unique_fd` may move to another thread |
| `<safe/net.hpp>` (POSIX) | `safe::resolve(host, port)` returns `result<std::vector<safe::address>>` | `getaddrinfo` hands back a linked list of raw pointers to free with `freeaddrinfo`; the header walks it |
| `<safe/parse.hpp>` | `safe::parse<T>(std::string_view)` for integers and floating point returns `result<T>`; `"12abc"`, `" 1"` and `""` are `invalid_argument`, too big is `result_out_of_range` (compare `error()` with a `std::errc`) | `std::stoi` throws and stops at the first bad character (`"12abc"` is 12); `std::from_chars` takes a pointer range checked code cannot form |
| `<safe/guarded.hpp>` | `safe::guarded<T>`: a mutex that owns its data (Rust's `Mutex<T>`). `lock()` returns a `safe::guard<T>`; `get()` or `*` on the guard gives the `T &` | A monitor class has to be written per type; this one holds any `T` |
| `<safe/synchronized.hpp>` | `safe::synchronized<T>`: a reader-writer lock that owns its data (Rust's `RwLock<T>`). `read()` returns a guard giving `const T &`, `write()` one giving `T &` | `std::shared_mutex` is refused: a method could write a field under the reader lock |
| `<safe/ref_counted.hpp>` | `safe::ref_counted<Count>` and `safe::atomic_ref_counted<Count>`: a holder of one share of a reference count that a library keeps in its own objects (a Python object, a COM interface). `Count` names the object type and gives `retain` and `release`; the copy, move, assignment and destructor are written once in the header. Checked code copies, moves and stores a holder and can't reach the raw pointer. `ref_counted` stays on its thread (Rust's `Rc`); `atomic_ref_counted` may move to another (Rust's `Arc`), for a `Count` whose `retain` and `release` may be called from any thread | a hand-written holder with a raw pointer field is refused, and `std::shared_ptr` keeps its own count |
| `<safe/join.hpp>` | `safe::join(f1, a1, f2, a2, ...)`: runs each `f(a)` on its own thread and returns when all are done (Rust's `thread::scope`, rayon's `join`). Each `a` is a named, non-const object that no other argument overlaps, and each function captures only owned data. |

A TCP echo without a descriptor number, pointer or length in it:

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
- `safecxx-std.apinotes` declares `guarded` sync, which holds only when `T` may move between threads: share it as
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
It doesn't have an API notes entry: share it as `std::shared_ptr<const safe::synchronized<T>>`, which the checker accepts when a
const `T` hands out nothing writable (a `const std::unique_ptr<int>` still gives `int &`, so
`synchronized<std::unique_ptr<int>>` cannot be shared). A thread that locks one it already holds, in either mode, stops.

A class in a system header is a monitor only if API notes annotate it as one: a `std::mutex` field there is not checked
against the monitor rules.

### A library that counts references: `safe::ref_counted`

Some C libraries count references inside their own objects (Python's `Py_IncRef` and `Py_DecRef`, COM's `AddRef` and
`Release`, GObject). A class that wraps one keeps a raw pointer, and the checker can't see the library's count, so
written in checked code it is refused. `<safe/ref_counted.hpp>` is that class, written once: you tell it the library's
two calls, and checked code gets a value it can copy, move and store.

Take a library with these four functions:

```cpp
struct Image;
Image *image_load(const char *path);   // returns a new object, count 1
void image_retain(Image *);            // count + 1
void image_release(Image *);           // count - 1, freed at 0
int image_width(const Image *);
```

The boundary is one header of yours, passed as `-isystem`. It is the only file that sees an `Image *`:

```cpp
#include <safe/ref_counted.hpp>
#include <string>

struct ImageCount {
  using object = Image;
  static void retain(Image *p) { image_retain(p); }
  static void release(Image *p) { image_release(p); }
};
using ImageRef = safe::ref_counted<ImageCount>;

// adopt: take over the one share image_load returned.
[[clang::trusted_interface]] inline ImageRef load(const std::string &path) {
  return safe::ref_counted_access::adopt<ImageRef>(image_load(path.c_str()));
}
// get: lend the pointer to the library for one call.
[[clang::trusted_interface]] inline int width(const ImageRef &img) {
  return image_width(safe::ref_counted_access::get(img));
}
```

Checked code uses `ImageRef` like any value:

```cpp
int main() {
  ImageRef logo = load("logo.png");   // count 1
  if (!logo)
    return 1;
  std::vector<ImageRef> all;
  all.push_back(logo);                // copy: retain, count 2
  all.push_back(std::move(logo));     // move: still 2
  return width(all[0]);               // both released when 'all' goes away
}
```

- **Copy** calls `retain`, **the destructor** calls `release`, and **a move** calls neither: the share passes to the
  new holder and the old one is left empty (`empty()`, or `if (!h)`).
- `safe::ref_counted_access::adopt`, `get` and `release` are the only ways between a raw pointer and a holder.
  Checked code can't call them (SCX0028), so it can't read the pointer or make a holder from one. You call them in
  the `[[clang::trusted_interface]]` functions of your header, one per library call you need, and those need review
  like an `__unsafe` member.
- A holder keeps its object alive, so it is not a borrow: `load` above may take its path by reference, and the
  result outlives the string.
- `safe::ref_counted` stays on the thread that made it (SCX0033 when it is handed to another), which is right for a
  library whose count is a plain integer. Use `safe::atomic_ref_counted` when the library's `retain` and `release`
  may be called from any thread.
- The holder doesn't allocate, and doesn't keep a count of its own. `std::shared_ptr` with a custom deleter would keep a
  second count next to the library's.

