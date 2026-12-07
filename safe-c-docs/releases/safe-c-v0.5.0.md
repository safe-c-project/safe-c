## What changed

Safe C++ programs can now do everyday I/O: read and write files, list directories, read their arguments and environment, and talk TCP. A `std::expected` must be checked before `*`, like `std::optional`. Blind rounds closed holes in lambda results, constructor initializers and `argv`. 0.4.7 was tagged but never published, so its changes are included here too.

**New in 0.5.0: Safe C++**
- **Files and directories:** `std::ifstream`, `std::ofstream` and `std::fstream` from a string, literal or `std::filesystem::path`; `std::filesystem` paths and operations (`exists`, `file_size`, `create_directories`, `remove_all`, `rename`, `copy_file`, ...); directory iterators as range-for ranges.
- **Arguments:** `std::vector<std::string> args(argv, argv + argc)` and `std::span(argv, argc)` over `main`'s own, never-written `argc` and `argv`.
- **Environment:** `if (const char *v = std::getenv("X")) { ... }`, with `v` only read inside the branch. `setenv`, `putenv` and `unsetenv` stay refused, as Rust 2024 made `set_var` unsafe.
- **Sockets and raw I/O:** `socket`, `bind`, `connect`, `listen`, `accept`, `close`, `setsockopt` in their standard shapes; `read`, `write`, `send` and `recv` (and a stream's `read`/`write`) take exactly `x.data(), x.size()` of one byte buffer.
- **`std::expected`:** `*e` and `e->` need a check first (`if (e)`, `if (!e) return`); `e.value()` and `value_or` stay allowed.
- A call through a function pointer may pass references to numbers and enums.
- Holes closed:
  - **Lambda results:** the result of calling a named lambda that captures by reference now borrows what the captures name, not only the closure. Before, `auto f = [&]() -> int& { return v[0]; }; int& r = f(); v.push_back(1); return r;` compiled.
  - **`argv` writes:** `argv[0] = t.data();` compiled, and a later read of `argv[0]` could be a use after free. `argv[i]` is now read-only, and calling `main` is refused.
  - **Constructor initializers:** a base or delegating constructor initializer may not keep a borrow of a by-value parameter or temporary.
- Fewer false positives from the RE2 port: loop-body temporaries, deep type nesting, C++23 span iterators, static const tables that point at other tables, `source_location` names, `thread_local` numbers.
- Uninitialized reads, missing returns and constant undefined behaviour are errors.

**New in 0.5.0: Safe C**
- Null facts survive comma expressions, chained assignments and steps to a tested member, and fields reached through an array element.
- An ordinary error no longer hides the flow checks (nullable pointers, locks, lifetimes) of other functions.
- `_Take` of a counted field keeps its bounds; counted casts from a char buffer check correctly at `-O1`.
- Block-scope `extern` mutable arrays are refused by the global race rule.

## From 0.4.7 (unpublished)
**Safe C++**
- `std::vector`, `std::array`, `std::deque`, `std::span` and `std::optional` of views are checked: what goes into the container adds to one borrow, and iterators and elements carry it.
- Classes with several independent borrows: `[[clang::lifetime_params(a, b)]]`, `[[clang::lifetime(a)]]` on fields and `[[clang::lifetimes(a = x)]]` on functions. Other compilers ignore the attributes.
- A `static` function's result borrows only what its body returns, so no `[[clang::lifetimebound]]` is needed for it.
- A view class method returning a view borrows what the object borrows, not the object.
- Input and output: `std::getline(std::cin, line)` and `std::cin >> number` are allowed; `std::print`, `std::println` and `std::format` are too. `std::cout` stays refused, and the error suggests `std::println`.
- More of the library: `std::expected`, `std::source_location`, `std::this_thread::sleep_for`/`sleep_until`/`yield`, `std::locale::classic` and `imbue`, an in-place `std::transform`, `std::span` over an array reference.
- Constants: `constexpr` and `static const char* const` string constants, and a `static const` table of numbers read by index, which traps when out of range.
- `main` reads `argv[i]`, checked against `argc` when it runs.
- Functions marked `[[clang::unsafe_buffer_usage]]` can only be called from `__unsafe` code.
- Library calls are read by the standard's signatures, not libc++'s internal names. Standard libraries other than libc++ are refused, since libc++'s hardening provides the bounds checks.
- Holes closed:
  - **Default arguments** are checked like function bodies. Before, a dangling borrow in a default argument compiled.
  - **Two iterators passed together** to a function must come from one container.
  - **20 holes** from a blind round on the new lifetime rules.
  - **View classes:** stale references after a view is assigned, and view method calls through `operator->`.
- Errors name the range-for loop and the copied view instead of compiler-made names.
- `swap` is refused only where the library could call it with one object twice.

**Safe C**
- An array with no length is an error outside `__unsafe`, since every access to it traps.
- `_Take`'s fallback (used when the compiler lacks the annotation) evaluates its argument once.
- No crash on compound assignment to a count field, and no ordering error on sums that bounds safety builds over a call's result.

**Gates**
- The Safe C++ gate checks that every program it expects to be refused is valid C++. On macOS this check had stopped at the first long path.
- The lit gate runs every Safe C and Safe C++ test at any depth.
- `safec-migrate` output is diffed against goldens.
