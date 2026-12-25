# Adopting Safe C++

> This page is for C++. For C see [Adopting Safe C](adoption.md).

[Back to the README](../README.md)

| | |
|---|---|
| Opt a file in | build it with `safec++` (`clang++ -fsafe-cxx`) |
| Check only, keep your compiler | `safec++ -fsyntax-only -fsafe-c-bounds=proven file.cpp` in CI |
| Opt out a block or function | `__unsafe { }`, or `__unsafe` on the function |
| Opt out a header not ported yet | mark its functions `__unsafe`, or call it only from files built without `-fsafe-cxx` |
| Build with GCC, MSVC or stock Clang | `#include <safe/config.hpp>` ([safe-cxx-std](../safe-cxx-std)) in files that use `__unsafe` or `__bounds_proven`: other compilers then see nothing there |
| Link with other files | same ABI, when both sides use the same libc++ settings ([details](safe-cxx.md#abi)) |
| Decide you don't like it | drop the flag; the file is standard C++, and other compilers ignore the attributes |

Run-time bounds checks come from hardened libc++, so build with libc++. Google runs hardened libc++ across its
production servers at an average 0.30% cost ([Google Security Blog](https://security.googleblog.com/2024/11/retrofitting-spatial-safety-to-hundreds.html)).

## Next

- [Instead of this, write this](write-cxx.md): the rewrites a port needs most
- [Writing lifetimes yourself](safe-cxx-details.md#writing-lifetimes-yourself)
- [Using C++ libraries](libraries-cxx.md)

## Libraries you don't control

See [Using C++ libraries](libraries-cxx.md).
