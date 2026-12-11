## What changed

Six outside issues fixed, a compiler crash found on the Linux kernel fixed, and moved-from values can be reused after `clear()`.

**Safe C++**
- **Outside issues fixed:**
  - #215 `std::declval` and anything else inside `decltype`, `sizeof` or `noexcept` is no longer checked as running code.
  - #219 concepts and `requires` expressions are allowed, including in `if constexpr`.
  - #216 `std::make_exception_ptr`, `std::throw_with_nested` and `std::rethrow_if_nested` are allowed. Storing a borrow in the exception is still refused.
  - #217 `set_symmetric_difference`, `fpclassify`, `isnormal`, the floating-point comparisons (`isgreater` and the rest), `nearbyint`, `rint`, `scalbn`, `scalbln`, `lerp`, `make_error_code`, `make_error_condition` and `filesystem::proximate` are allowed.
  - #212 calling a `std::function` whose parameters are views is allowed. Storing a borrowing lambda in one is still refused.
  - #213 `p->field` reads on a `const std::unique_ptr` get the same verdict as `(*p).field`. Writes are refused either way.
- **Reusing a moved-from value:** `v.clear()` on a moved-from container, or any call marked `[[clang::reinitializes]]`, counts as giving it a new value.
- **A function can no longer empty its caller's smart pointer behind its back.** A `std::unique_ptr<T>&` or `std::shared_ptr<T>&` parameter is non-null, like smart-pointer members: moving out of it, `reset()`, `release()` and `= nullptr` are refused in the callee. Declare it `std::unique_ptr<T> _Nullable &` to opt out; the caller then checks it after the call. Before, this compiled and trapped at run time.
- Five other requests were declined, each with a rewrite that compiles today: #210, #211, #214, #218, #220.

**Safe C and Safe C++**
- **Crash fixed:** a call argument that already had an error crashed the compiler. Found by running Safe C on the Linux kernel's Renesas clock drivers (`FIELD_GET` on a `container_of` result). It also happened with plain `-fbounds-safety -Weverything`.

**Upgrading**
- A function that empties a `std::unique_ptr&` or `std::shared_ptr&` parameter now needs `_Nullable` on it, and callers need a check before using the pointer again. Replacing it with `std::make_unique` is still fine.
