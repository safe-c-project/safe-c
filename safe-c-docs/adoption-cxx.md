# Adopting Safe C++

> This page is for C++. For C see [Adopting Safe C](adoption.md).

[Back to the README](../README.md)

| | |
|---|---|
| Opt a file in | build it with `safec++` (`clang++ -fsafe-cxx`) |
| Check only, keep your compiler | `safec++ -fsyntax-only -fsafe-c-bounds=proven file.cpp` in CI |
| Opt out a block or function | `__unsafe { }`, or `__unsafe` on the function |
| Opt out a header not ported yet | annotate its functions `__unsafe`, or call it only from files built without `-fsafe-cxx` |
| Build with GCC, MSVC or stock Clang | `#include <safe/config.hpp>` ([safe-cxx-std](../safe-cxx-std)) in files that use `__unsafe` or `__bounds_proven`: other compilers then don't see anything there |
| Link with other files | same ABI, when both sides use the same libc++ settings ([details](safe-cxx.md#abi)) |
| Decide you don't like it | drop the flag; the file is standard C++, and other compilers ignore the attributes |

Run-time bounds checks come from hardened libc++, so build with libc++. Google runs hardened libc++ across its
production servers at an average 0.30% cost ([Google Security Blog](https://security.googleblog.com/2024/11/retrofitting-spatial-safety-to-hundreds.html)).

## Errors you can't fix yet

No flag turns an error off. Put the smallest piece of code that needs it in an `__unsafe { }` block, with a comment that
says why it is safe. Everything outside the block is still checked.

Code that is new to Safe C++ often has many `SCX0028` errors: the checker doesn't have information about a library function or
class, so it can't tell what the call keeps, changes or frees. What to do depends on where the function comes from:

| From | Fix |
|---|---|
| Another library | describe it once in an API notes file next to its headers: [Using C++ libraries](libraries-cxx.md) |
| The standard library | use a listed alternative from [Errors and fixes](errors.md#scx0028), or `__unsafe`. If it should be listed, [open an issue](https://github.com/safe-c-project/safe-c/issues) |

To see the other errors first, filter these out. Clang stops after 20 errors unless you raise the limit:

```console
$ safec++ -fsyntax-only -fsafe-c-bounds=proven -ferror-limit=0 file.cpp 2>&1 | grep 'error:' | grep -v SCX0028
```

## Next

- [Errors and fixes](errors.md): the rewrites a port needs most
- [Writing lifetimes yourself](safe-cxx-details.md#writing-lifetimes-yourself)
- [Using C++ libraries](libraries-cxx.md)

## Libraries you don't control

See [Using C++ libraries](libraries-cxx.md).
