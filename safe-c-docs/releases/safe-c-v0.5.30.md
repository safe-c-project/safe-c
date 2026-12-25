This release closes a hole that let a C program call a function with a null pointer it can't take, and fixes a 0.5.29 regression with legacy headers. Everyone on 0.5.29 should upgrade.

**May break your build**

- **A function pointer's type must agree with the function about null (C).** This is now an error:

  ```c
  int first(int *_Nonnull p) { return *p; }
  typedef int (*callback)(int *_Nullable);
  callback c = first;   // error: a caller of 'c' may pass null
  ```

  Declare the parameter `_Nullable` in the function and test it, or take `_Nullable` out of the pointer's type. The same goes for a result that may be null stored in a type that says it can't be, and for a cast (`SC0042`).

- **`_Pre` is an error in Safe C++.** Only Safe C proves it. A C++ call to a C function that has one is refused too (`SCX0231`). Test the condition in the function.

**Fixed**

- **A file can define the functions its legacy header declares (C).** 0.5.29 took them for the C library's and refused the calls.

**New**

- **Every bounds error has a code (C).** Errors from `-fbounds-safety` now end in `SC0032` to `SC0035`, each with a page.
- **Messages say "annotate" and "view class"**, not "mark" and "`[[gsl::Pointer]]` class". Scripts that match the old text need an update.

**Docs**

- [Errors and fixes](https://safe-c-project.github.io/docs/errors-c/): each error with the code that causes it, the fix, and why the fix works.
- [Linking with other code](https://safe-c-project.github.io/docs/linking/) and a [trust model](https://safe-c-project.github.io/docs/trust-model/) for both languages.
- `[[clang::lifetime_params]]` is the one annotation for a view class. `[[gsl::Pointer]]` in existing libraries still works.

**Packages:** Linux x86-64 and arm64, Windows, and macOS arm64.
