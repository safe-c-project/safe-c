## What changed

Fixes from [issue 8](https://github.com/safe-c-project/safe-c/issues/8) (a first port of jsmn and inih), one compile-time fix, and
better messages. Nothing that compiled under 0.4.3 is refused now. 0.4.5 is 0.4.4 plus a fix to a test check that kept the macOS package from being built; 0.4.4 has Linux packages only.

**Safe C**
- A slice of a local array passed as a string (`buf + off`, `&buf[off]`) is checked as the array itself, so correct code that
  passed such a slice to `printf("%s")` or `strlen` is accepted. Without a terminator it still stops at run time.
- A struct whose fields hold `__terminated_by` arrays no longer makes compile time grow with the array's size
  (`struct name { char s[8] __null_terminated; } a[N]` took about 1 s per 10 million elements; now constant). An uninitialized
  array of them gives one error instead of one per element.
- Clearer errors:
  - a function that returns a borrow gets a hint saying what to write;
  - a struct holding pointers passed as `void *` gets its own message, which names the cast helper;
  - the `__counted_by` fix-it is a separate note at the declaration;
  - `__unsafe` on a declaration it cannot cover says so, with a hint for each case;
  - `returns_nonnull` points to `_Nonnull`.

**Safe C++**
- A range-for over a container whose own `begin()`/`end()` come from a system header, are `__unsafe`, or only hand out a
  member's iterator no longer reports the range as invalidated.

**Docs and install**
- An install section in the README (Homebrew, release packages, `install.sh`, which now picks the Linux arm64 package on arm64).
- Contributor guide: Safe C++ is open for contributions, and every test gate is listed.
