This release closes a hole in Safe C++ that accepted a use-after-free through a function that takes a view or iterator. Everyone using Safe C++ should upgrade. Safe C is unchanged.

**May break your build**

- **A result of a function the checker knows nothing about may point anywhere inside its argument (C++).** This was accepted and is now an error:

  ```cpp
  std::span<Node> kids(std::span<Node> s) { return std::span<Node>(s[0].children); }

  auto r = kids(roots);
  roots[0].children.reserve(1000);  // may free what r points to
  use(r[0]);                        // error: 'r' points into 'roots', which a later call may move or free
  ```

  It applies to a function with no entry in the library table and no written `[[clang::lifetimes]]`, and to a view such a function may re-point through a reference parameter. The error also appears when the change is unrelated to the result, since the checker no longer guesses how deep the result points. Take the result again after the change, keep an index, or write the lifetime in the function's signature (`SCX0004`).

**Fixed**

- **The compiler follows the proved rule for calls (C++).** For a view or iterator argument it assumed the result pointed at the same elements as the argument. The proof in `safe-c-lean/SafeCxx/Compose.lean` never had that shortcut. Of 2,172 generated programs that take such a result, change its source and use it, 0.5.30 accepted 258 that fail under AddressSanitizer; this release accepts none.

**New**

- **Gate `cxxdepth`**: about 48,000 generated programs that take a borrow through a user function or a library member, change what it points into, and use it. User functions are judged by the proved rule; library members by AddressSanitizer.

**Packages:** Linux x86-64 and arm64, Windows, and macOS arm64.
