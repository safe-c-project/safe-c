## What changed

Four outside issues fixed, and smart-pointer members can no longer be read while null.

**Safe C++**
- **Outside issues fixed:** #200 a result cast to `void` (`(void)s.insert(1)`) is accepted like the bare statement; #198 `(*p).val()` on a `const std::unique_ptr` is accepted where `p->val()` was, and binding `*p` to `const T&`; #199 returning `sv.substr(...)` or `sp.subspan(...)` of a view parameter no longer warns about stack memory; #197 `std::bit_cast` is allowed between integers (not `bool`), `std::byte`, `float`, `double` and arrays of those, so the `reinterpret_cast` hint now names something you can use.
- **Smart-pointer members are non-null unless declared `_Nullable`**, checked at compile time (like P3390's `std2::box` and `optional<box>`). Every constructor must set a non-null member; `reset()`, `release()`, `= nullptr` and moving out are refused where they happen (a move constructor may empty its source). A `_Nullable` member must be checked before use in each function. `weak_ptr::lock()` results must be checked. Before, a member reset in one method and read in another compiled and trapped at run time.
- **The nullability analysis is on under `-fsafe-cxx`**, with its findings as errors.
- **`safe::rw_guarded` is now `safe::synchronized`**, the name folly and the C++ proposal use.
- **A range-for loop's hidden iterator** gets the same rules as a named one (blind round 24, `std::filesystem::path`).

**Safe C and Safe C++**
- An infinite loop stays a loop, and reaching unreachable code traps.

**Upgrading**
- Code with a `std::unique_ptr` or `std::shared_ptr` member that is set after construction or emptied on purpose now needs `_Nullable` on the member and a check (`if (p)`) before each use. The RE2 port hits this at 17 places.
- Rename `safe::rw_guarded` to `safe::synchronized`.
