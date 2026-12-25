# Linking with other code

When you link, Safe C and Safe C++ check that every function and global your files share was built with the same checks and declared
the same way everywhere. If not, the program doesn't link:

```text
Undefined symbols:
  "___safec_type_differs_or_defined_without_safe_c.twice.645B26164A2CB1C1"
```

| Part of the name | Meaning |
|---|---|
| `__safec_type_differs_or_defined_without_safe_c` | the check that failed. In C++ it is `__safecxx_defined_without_safe_cxx_or_differently` |
| `twice` | the function or global |
| `645B26164A2CB1C1` | a hash of its type and annotations, as the calling file declares it |

There are two causes:

| Cause | Fix |
|---|---|
| The file or library that defines `twice` was built without Safe C | see [below](#calling-a-library-built-without-safe-c) |
| Two files declare `twice` differently | put the declaration in one header that both files include |

In C, files built with `-fno-strict-aliasing` and files built without it don't link together either. Build them all the same way.

## Calling a library built without Safe C

| What you do | C | C++ |
|---|---|---|
| Build the library with Safe C too | yes | yes |
| Declare the function `__unsafe` | yes | yes |
| Write a [types file](types.md) for its header | yes | no |
| Put `#pragma clang safe_c legacy` in its header, and call it from `__unsafe` code | yes | no |

One function, in C or C++:

```c
__unsafe int twice(int x);   // you vouch for it
```

A header you haven't ported yet, in C. The pragma alone isn't enough for most functions. The compiler still doesn't know what the function frees, keeps or shares between
threads, so it refuses the call and says to use a types file or `__unsafe`.

```c
#include "old.h"             // starts with #pragma clang safe_c legacy

int y;
__unsafe { y = twice(21); }
```

If the function takes or returns pointers, call it from a small `__unsafe` function instead, whose signature says what it frees and keeps.

The other direction works as it is: plain C and C++ can call a library built with Safe C.

## Turning the check off

`-fno-safe-c-link-check` turns it off for everything one C file uses. Nothing then checks that the other files agree with it. Safe C++
doesn't have this option.

## What the check covers

| | C | C++ |
|---|---|---|
| Type, including the size of an array | yes | yes |
| Annotations and lifetimes | yes | yes |
| Layout of the structs and classes in its type | yes | yes |
| Inline functions whose bodies differ between files | C++ only | the program stops when it starts |
| Virtual calls into a class defined in an unchecked file | C has none | **no** |

## Why it matters

```c
// a.c
const int table[1] = {7};

// b.c
#include <stdio.h>
extern const int table[1000];
int main(void) {
  printf("%d\n", table[500]);
}
```

C compiles each file on its own, so plain C builds this and reads past the end of `table`. Safe C refuses to link it.
