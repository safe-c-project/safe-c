## What changed

Safe C++ is stricter about trusted library code, and checked code no longer hands raw pointers to POSIX I/O.

**Safe C++**
- **130 blind-round holes closed** (round 22), all where checked code met library headers: raw pointers from library functions, global functions vouched for by name only, mutable library globals, view and owner classes changed through their methods, builtins never checked against the library list (`__builtin_memset` past an array), and float-to-int conversions, which now saturate as in Safe C and Rust.
- **No raw pointers to POSIX I/O.** `send`, `recv`, `read`, `write`, `poll`, `bind`, `connect`, `accept`, `setsockopt` and the rest refuse pointer arguments in checked code; the error names the `safe::` call to use instead.
- **`safe::` headers** (`safe-cxx-std`): pointer-free wrappers for sockets, file descriptors, addresses, DNS, parsing and locked data, plain C++17. `safec++` puts them on the include path. They are also attached alone as `safe-cxx-std-headers.tar.gz`, for builds that use another compiler; see `safe-cxx-std/README.md` for the CMake snippet.
- **Outside issues fixed:** #137, #138, #139, #140, #141, #144, #145, #146 (system-header classes and `__unsafe` declarations, string literals into string containers, `<cmath>`/`<bit>`/`<complex>`, chrono calendar types, `iter_swap`, statics of plain structs), and a compiler crash (#148).

**Trust model**
- `safe-c-docs/trust-model.md` writes down the split Rust uses: checked code, trusted code, and the declaration as the contract between them. A library body that breaks its own declaration is a bug in that library, not a checker hole. Blind rounds now enforce this: the judges refuse attacker-written trusted headers.

**Known issue**
- `safe::guard` (from `safe::guarded<T>::lock()`) does not yet get the rules `std::unique_lock` gets: checked code can free the `guarded` object, or return a struct holding a guard, while the guard is alive. Keep a guard in a local scope that ends before its `guarded` object does. Fixed in the next release.
