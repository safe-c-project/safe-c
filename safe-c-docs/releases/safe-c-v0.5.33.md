Safe C can now check lock order and state what a function returns with `_Post`, Safe C++ closes the null smart pointer holes and gains a holder for library reference counts, and there is a Windows (MinGW) build.

**May break your build**

- **A smart pointer must be proven non-null before it is dereferenced or passed on (C++).** One that nothing proves to hold an object counts as maybe-null. This covers arguments (unless the parameter is `_Nullable`), elements of containers, captures of lambdas, and members. Eleven shapes that compiled and then dereferenced null are refused.

  ```cpp
  void show(std::unique_ptr<Page> p);
  std::unique_ptr<Page> _Nullable find(int id);
  void f(int id) {
    auto q = find(id);
    show(std::move(q));        // error: q may be null
    if (q) show(std::move(q)); // ok
  }
  ```

- **`std::optional` and `std::expected` must be checked before `*o` or `o->` (C++),** as a parameter, a member or an element.
- **A null check ends when the object is changed through another name (C++),** such as a reference, a view or an element of a container.
- **`reset()` and `release()` on a container's smart pointers inside a range-for are refused (C++).**
- **Assigning to a library container ends the references into its old value (C++).** `s = "text"` after taking `s.data()` used to keep the pointer alive.
- **Attributes need a rule (C++).** Safe C++ refuses the attributes the optimizer believes without checking (`returns_nonnull`, `nonnull`, `pure`, `const`, `malloc` and the rest of Safe C's list), and any declaration or type attribute it has not decided about. The error says whether the attribute is not implemented or is for another language.
- **Null pointers in four more places (C).** A pointer that may be null is refused in an initializer for a nonnull member or element. A function that tests a parameter for null and later uses it without the test is accepted, and the calls that pass it null are refused.
- **Leaks in two more places (C).** A struct without a name that ends while it owns memory, and a local array that is given owners and never has one taken out.
- **`musttail` (C).** The call can't be given a pointer to a variable of the function it replaces, or a large struct by value.
- **`-w` doesn't turn off Safe C errors** that Clang reports as warnings.
- **`_Pre` errors print SC0054.** They printed the bounds code SC0031.

**New**

- **Lock order (C).** Two locks held together need a declared order on the lock variables, with `_Acquired_before` or `_Acquired_after`. Taking them in another order is refused in one function, through calls, and across files, so threads can't deadlock on them.

  ```c
  static struct mutex accounts = MUTEX_INIT;
  static struct mutex log_lock _Acquired_after(accounts) = MUTEX_INIT;
  ```

- **`_Post(cond)` (C).** States what a function returns. Each `return` must prove it at compile time, and callers use it without a run-time check:

  ```c
  int clamp_index(int i, int n) _Pre(n > 0) _Post(0 <= _Result && _Result < n);
  ```

- **A warning when a call drops the result of `fclose`, `fflush`, `rename`, `write`, `setuid` or 151 other C library functions (C),** with the same list on every C library. Check the result, or write `(void)` before the call. Builds with `-Werror` will stop on these.
- **`<safe/ref_counted.hpp>` (C++).** `safe::ref_counted<Count>` and `safe::atomic_ref_counted<Count>` hold one share of a reference count that a library keeps in its own objects (a Python object, a COM interface). The [libraries page](https://safe-c-project.github.io/docs/libraries-cxx/) has a worked example.
- **Windows: a self-contained MinGW toolchain** for x86_64 and AArch64, contributed from outside the project.
- **The command line may raise libc++'s hardening mode (C++)** to extensive or debug. Lowering it is still refused.
- **Proven bounds accept a call's result passed on with its own count (C),** without storing it in a local first.
- **`&a == &b` and `&a != &b` are accepted (C++).**
- **API notes apply to a header a library includes through `..` (C++).**
- **A rule broken several times in one function is explained once (C++).** Each later error is still reported at its own place.
- **Playground: a switch between run-time and proven bounds.**

**Fixed**

- **A compiler crash (C++)** on a pointer stored in a global inside a `try` block. It is now reported as an error.

**Docs**

- [Undefined behavior](https://safe-c-project.github.io/docs/undefined-behavior/): an answer for each of the 221 entries in the C standard's list, checked by a gate.
- The 11 rules are written as requirements ("shall"), each with its common name and a link to its errors.
- [Safe C and Fil-C](https://safe-c-project.github.io/docs/fil-c/): what each catches, and what hardened libc++ adds.
