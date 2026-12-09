## What changed

Seven outside issues fixed, a reader-writer lock for Safe C++, and the `safe::guard` hole from 0.5.3 closed.

**Safe C++**
- **Outside issues fixed:** #174 (an ordinary nested container such as `std::map<std::string, std::vector<std::vector<std::string>>>` hit the nesting limit, with a garbled "std::a type nested too deeply" error), #175 `std::dynamic_pointer_cast`, #176 `<filesystem>` queries (`status`, `canonical`, `relative` and the rest, throwing and `error_code` forms), #177 `std::exception_ptr`, `std::bad_cast`, `std::ios_base::failure`, #178 six single-range algorithms (`partition`, `partition_point`, `is_sorted_until` and others), #179 `std::as_bytes` on a span of const padding-free elements, and `std::this_thread::get_id` (#180).
- **`safe::rw_guarded<T>`**, a reader-writer lock that owns its data, like Rust's `RwLock<T>` and Circle's `std2::shared_mutex<T>`: readers run in parallel and only get `const T&`, a writer gets `T&` alone. Raw `std::shared_mutex` and `std::shared_lock` stay refused (a method holding a reader lock could still write), and their error now names `safe::rw_guarded`.
- **`safe::guard` fixed** (the known issue in 0.5.3): its destructor counts as a use of the `guarded` object, and a struct field holding a guard is refused, as for `std::unique_lock`.
- **A library global holding a raw pointer, reference, view or `std::function` is refused**, even when it is `const`.
- **Error messages** no longer say a refused library call is "not on the list yet": the list is what is proven, not a queue.

**Safe C**
- Parentheses around a call argument no longer change the verdict: `memset((v), 0, n)` was refused with ownership checks on while `memset(v, 0, n)` was accepted (found by the lz4 port).

**Requests**
- `safe-c-docs/trust-model.md` now says which refused code we change the checker for: bugs, plain library entries, and standard safe primitives that Rust and Circle also ship. Anything else gets a rewrite that compiles today. The new issue template states this.

**Ports**
- lz4 v1.11.1 under Safe C: [safe-c-project/lz4-safe-c](https://github.com/safe-c-project/lz4-safe-c), 98% of lines checked, byte-identical output.
- cxxopts under Safe C++: [safe-c-project/cxxopts-safe](https://github.com/safe-c-project/cxxopts-safe), 81% of lines checked.
