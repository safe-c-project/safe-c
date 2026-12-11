## What changed

Safe C++ gets trusted classes (`class __unsafe`) for the few types that need raw pointers inside, a link-time check that a checked file only calls checked code, and fixes for every hole the blind red-team rounds found since 0.5.0. This is also the first release with a macOS package since 0.4.6.

**New in 0.5.1: Safe C++**
- **Trusted classes:** `class __unsafe` may hold raw-pointer and view fields behind a checked interface (rules T1-T16 in `safe-c-docs/safe-cxx.md`). Their checked members may use `std::unique_ptr` and `std::vector` fields of other trusted objects.
- **Link check:** a checked file links only against function bodies that were checked too, or that are declared `__unsafe`. Calling into an unchecked file fails at link time instead of passing silently.
- **Library notes:** thread rules and owner/view kinds for library classes come from API notes (`safecxx-std.apinotes`) instead of names in the compiler. A system header is trusted only where it is vouched for.
- **Locks:** a `lock_guard`, `unique_lock` or `scoped_lock` may not outlive the mutex it unlocks.
- Holes closed: fold results that hold borrows, `inet_pton` into the wrong field, views of user range classes after reallocation, `resize_and_overwrite` and `ios_base::iword`/`pword`, and a number converted to a view-class constructor parameter inside `emplace_back`/`make_unique`.

**Safe C and both**
- Return-address signing and branch-target checks on aarch64 Linux, CET on x86-64 Linux, on by default.
- Fixed a compiler crash on an `__ended_by` local initialized from a call.
- Windows x64 Safe C++ checker package.

**Docs:** a "Write this, not that" section in the README with common C and C++ memory bugs, the error each gets, and the fix. The Circle comparison lives in [p3390-vs-fsafe-cxx](https://github.com/safe-c-project/p3390-vs-fsafe-cxx).
