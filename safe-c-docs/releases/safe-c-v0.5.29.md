This release fixes two holes that let a C program read past the end of an array, and several compiler crashes. Everyone on 0.5.28 or earlier should upgrade.

**May break your build**

- **A count must be in the same struct as its pointer, or in a struct inside it (C).** This is now an error:

  ```c
  struct Parent {
    int n;
    struct Child { int *__counted_by(n) items; } child;   // error: 'n' is in Parent
  };
  ```

  A function that only has a `Child` can't reach `n`, and the compiler used another field as the count. Move the count into `Child`. The same goes for `__ended_by`. Anonymous structs still work.

- **Your program can't define its own `read`, `strnlen`, `isdigit` or another C library function the checks rely on (C).** Your version replaces the library's in every file. With `-fsafe-c-bounds=proven`, a `read` that returned more than it was asked for led to a read past the end of an array. This was only an error if the file included the header. Use another name, or define it `__unsafe`. Your own `abort` or `exit` is fine if it is declared `noreturn`, because the compiler checks that it never returns.
- **Passing a pointer that may be null to `strnlen` is an error (C)**, as it is for `strlen`.

**New**

- **`strnlen` takes a string (C).** `strnlen(s, 64)` compiles when `s` is `__null_terminated`. Before, it only took a buffer of known size.
- **A macro can declare two variables with the same name (C).** Each one is checked separately.
- **No "unneeded `__unsafe`" warning on a C library function you define yourself (C).** It has to be `__unsafe`.
- **`struct s a[4] = {[0 ... 3] = {n, p}}` compiles** when `p` is counted by `n`.

**Safer**

- Passing an atomic object to your own function named `free` was trusted like the C library's `free` (C).
- A class named like one from the C++ library was trusted as if it were the library's (C++).

**Crashes fixed**

- A constant index wider than 64 bits.
- A wide string that fills its array.
- A function redeclared with a count that names a global.
- `_Atomic(int *_Nullable)` locals, `__builtin_nontemporal_store` of a pointer with bounds, and calls to a function with an `int p[n][n]` parameter. These are now normal errors.
