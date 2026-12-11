## What changed

Linux packages that build programs on a bare machine, clangd in the packages, an annotation migration tool, your own container classes in Safe C++, two compiler crashes fixed (issues [31](https://github.com/safe-c-project/safe-c/issues/31) and [34](https://github.com/safe-c-project/safe-c/issues/34)), and a plainer message for the most common Safe C++ error.

**Safe C**
- A misused `_Take` (on an `int`, or on a field that is not `_Nullable`) inside `__unsafe` code is an error instead of a compiler crash; on a non-pointer it says `'_Take' needs a pointer, not 'int'`.
- A union holding a struct that ends in an uncounted flexible array member (such as glibc's `struct cmsghdr`) can be zero-initialized: `= {}` no longer crashes the compiler, and `= {{0}}` is no longer refused. Writing elements into such an array is still refused, and any index into it traps.

**Safe C++**
- Container classes of your own: mark the class `[[gsl::Owner(T)]]` and its storage methods `__unsafe`, and code using it gets the same checks as code using `std::vector`. Accessors with a const twin (`operator[]`, `begin`, `find`) don't end other borrows; `push_back` and the like do.
- The invalidation error says what dangles and how to fix it:
  `'r' points into 'v', which a later call may move or free before 'r' is used`, with notes at the call and at the use.

**Packages and tools**
- Linux packages ship their own linker (`ld.lld`), compiler-rt and a hardened static libc++, so `safecc` and `safec++` build and link programs on a machine with no gcc or binutils; `safec++` builds on Linux, not only checks.
- `clangd` and `clang-scan-deps` are in the packages ([issue 37](https://github.com/safe-c-project/safe-c/issues/37)): editors show Safe C and Safe C++ errors as you type. Ownership errors (use after free, leaks) show on macOS; on Linux clangd does not report them yet.
- `safec-migrate` (`clang/utils/safe-c/migrate`) adds `__counted_by` annotations to unmodified C from ClangIR dataflow facts, reading a project's `compile_commands.json` (`-p`): 304 annotations across 17 projects, no new errors.

**Safe C libraries**
- `recv`, `send`, `recvfrom` and `sendto` are checked on macOS too (Apple's SDK does not annotate them).
- `net.h` in safe-c-std: listen, accept, connect, send and receive on any IPv4 or IPv6 address, with lengths checked, plus systemd socket activation.
- A call into a library with no types file names the file to add: `no types file declares 'inet_pton'; to check its calls, add '~/.safe-c/types/arpa/inet.h' ...`; the docs list the libraries that have one.
