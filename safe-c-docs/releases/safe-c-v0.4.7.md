## What changed

Safe C++ can hold borrows in more places: containers and `std::optional` of views, classes with several lifetimes, and contracts inferred from function bodies. It reads input with `std::getline`, prints with `std::println`, and works from the standard's signatures rather than libc++ internals. Several holes found by blind rounds are closed, including default arguments, which were not checked before. Ports of yaml-cpp and LevelDB drove most of the smaller fixes.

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
