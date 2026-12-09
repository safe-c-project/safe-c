# Adopting Safe C and Safe C++

> Both are adopted one file at a time. The table below covers both; the rest of the page is Safe C, and [Safe C++](#safe-c-lifetimes) is at the end.

[Back to the README](../README.md)

| | Safe C | Safe C++ |
|---|---|---|
| Opt a file in | build it with `safecc` (`clang -fsafe-c`) | build it with `safec++` (`clang++ -fsafe-cxx`) |
| Check only, keep your compiler | `safecc -fsyntax-only file.c` in CI | `safec++ -fsyntax-only file.cpp` in CI |
| Opt out a block or function | `__unsafe { }`, or `__unsafe` on the function | same |
| Opt out a header not ported yet | `#pragma clang safe_c legacy` at its top | mark its functions `__unsafe`, or call it only from files built without `-fsafe-cxx` |
| Link with other files | same C ABI as plain C | same ABI, when both sides use the same libc++ settings ([details](safe-cxx.md#abi)) |
| Decide you don't like it | drop the flag; `safec.h` turns Safe C's annotations into nothing for GCC, stock Clang and MSVC (`_Take` needs GNU C) | drop the flag; the file is standard C++, and other compilers ignore the attributes |

Run-time bounds checks need a Safe C build (`safecc`), or libc++ for Safe C++. Clang's own annotations (`_Nullable`,
`__counted_by`, `_Guarded_by`, `_Noescape`) keep working in any Clang; only Safe C's (`_Owned`, `_Take`, `_View`, ...)
depend on this project. [Which annotations are which](status.md#which-annotations-mean-something-without-safe-c).

## Same code, any compiler

Safe C does not lock you in. Every annotation comes from one header, `safec.h`:

- **With the Safe C compiler** and `-fsafe-c`, the annotations are checked and the
  safety rules are enforced.
- **With GCC or any Clang** (Xcode's, a stock one), `safec.h` defines every annotation
  as nothing, or as the plain GNU C it stands for. The same source compiles as ordinary
  C, without the checks. `_Take` needs GNU C (a statement expression): it does not build on MSVC.
- **Stock Clang and `-Wnullability-completeness`.** Once a header has one `_Nullable`, stock Clang warns about
  every other pointer in it that has no nullability. Wrap the header in `#pragma clang assume_nonnull begin` and
  `#pragma clang assume_nonnull end`: the unmarked pointers become `_Nonnull`, which is what Safe C assumes anyway,
  and Safe C accepts the pragma.

`safec.h` is a single file with no dependencies. The Safe C compiler ships it; for other
compilers, copy [`clang/lib/Headers/safec.h`](../clang/lib/Headers/safec.h) into your project
(Apache 2.0 with LLVM exceptions, like the rest of LLVM). `-fsafe-c`
includes it automatically.

## Adopting Safe C, one file at a time

Nobody annotates a whole codebase at once. Safe C is adopted per file, and the code
builds and ships at every step.

- **Start as a checker.** `safecc -fsyntax-only file.c` checks a file and writes nothing, so it can run in CI
  while the build keeps using your current compiler. Every compile-time rule is enforced this way; the run-time
  bounds checks come only from building with `safecc` ([status](status.md#you-do-not-have-to-build-with-it)).
- **The unit is a file.** `-fsafe-c` is a per-file flag. Safe files and plain C files link
  together unchanged: same ABI.
- **Four levels per file:**

  | Level | What it means | What you get |
  |---|---|---|
  | 0. Plain C | untouched | builds as before |
  | 1. Annotated interface | the header has `_Nullable`, `__counted_by`, ... | every safe caller is checked against it |
  | 2. Safe, with `__unsafe` | `-fsafe-c`, the hard spots wrapped in `__unsafe` | everything outside those blocks is checked |
  | 3. Fully checked | `-fsafe-c`, no `__unsafe` | every rule is checked |

  Ownership can be left off for a file that is not ready: `-mllvm -safe-c-ownership=false`.

- **Calling code that is not safe yet.** Put `#pragma clang safe_c legacy` at the top of
  a header that is not ready. Safe C then treats it like a system header: its code is not
  checked and its declarations are trusted. The trust boundary is one searchable line per
  header, not one `__unsafe` per call, and `-Rsafe-c-unsafe` lists every legacy header in
  a build. The pragma is an error in the file being compiled (that file is always
  checked), and outside Safe C it does nothing. `#pragma clang system_header` in a user
  file is rejected, so this is the only way to declare one. Not yet done: requiring
  legacy declarations' pointers to be checked before use (today they are trusted as
  declared).
- **Order:** code that handles untrusted input first (parsers, decoders, protocol
  handlers), where most memory-safety CVEs are; leaf utilities next; the core last.
- **Tooling** (planned): an annotator that proposes annotations from inference and
  compiler fix-its, each one checked by the compiler; a report of each file's level and
  `__unsafe` count; and a CI ratchet, so a file that reaches level 2 never goes back.

## Callbacks that take a `void *user`

Many C libraries hand your callback a `void *` that you passed in (inih's `ini_parse`, `qsort_r`,
`sqlite3_exec`). The callback casts it back to its own struct. Safe C refuses that cast, since a `void *`
can point at anything: `converting 'void *__single' to 'struct cfg *' can treat memory as the wrong type`.
Passing a struct that holds pointers as the `void *` is refused too, at the call.

The recommended way is two one-line `__unsafe` functions, one for each direction, so the unchecked part
is two lines you can audit:

```c
typedef int (*cb_t)(void *user);
int run(cb_t cb, void *user);

struct cfg { int v; const char *_Static _Nullable name; };
__unsafe static void *cfg_to_user(struct cfg *c) { return c; }
__unsafe static struct cfg *cfg_from_user(void *user) { return user; }

int my_cb(void *user) { struct cfg *c = cfg_from_user(user); return c->v; }
int main(void) { struct cfg c = {1, 0}; return run(my_cb, cfg_to_user(&c)); }
```

The promise is that every call that passes `cfg_to_user(&c)` goes to a callback that uses
`cfg_from_user`. If the struct has no pointers, only the second helper is needed. inih's tests do this
in `user_value()` ([inih port](../safe-c-notes/ports/inih/PORT.md)).

## Why a fork and not a set of flags

Even where Clang has a feature, a set of flags does not give a guarantee:

- **Pieces are missing.** Bounds-carrying pointers are only in Apple's fork. Flow-sensitive
  null checking, ownership and `__unsafe` are only in this one.
- **Most of it is warnings.** Any of them can be turned off with `-Wno-...` or a pragma.
  Under `-fsafe-c` they are errors that no flag or pragma can lower.
- **Flags can be dropped.** One missing flag in one build file silently removes a check.
  `-fsafe-c` rejects the flags that would weaken it (`-fno-bounds-safety` and so on).
- **The defaults are wrong.** Upstream, an unannotated pointer means "unknown".
  Under `-fsafe-c` it means non-null and exactly one element, so forgetting an
  annotation is a compile error, not a hole. The exception is code you choose to trust:
  system headers, `-isystem` directories and headers marked legacy.
- **The escape hatch must be visible.** The only way out is `__unsafe { }` in the
  source, where a reviewer can see and search for it.

## Standards and portability

The C standard committee is unlikely to adopt any of this soon, and it does not need to.
Compiler extensions are how C has always moved: GNU C, `__attribute__`, Apple's blocks,
Microsoft's SAL. Safe C code stays portable through `safec.h` (see [Same code, any
compiler](#same-code-any-compiler)).

The code is still C. It compiles with the normal C ABI and links with any C library.

## Plain C libraries

A C library nobody checked is not safe to call, and Safe C does not try to make it so. Put its header in a `-isystem` directory and call it from a small
function marked `__unsafe`, which is responsible for what it passes.

## Safe C++: lifetimes

Most lifetimes are never written, like Rust's elided ones: a function's result borrows from its
parameters, and a method's from its object.

```cpp
std::string_view first_word(const std::string& s);

std::string_view w = first_word(std::string("hello world"));
// error: temporary object does not live long enough
```

**Structs that hold references.** Most of the time you don't write lifetimes. If a function takes a
`std::string` and returns a `std::string_view`, the compiler assumes the view points into that string.

That breaks down when a struct holds views. Here `Entry` holds two `string_view`s, and `make` fills them from
two different strings. Nothing in plain C++ says which string each view points into, so the compiler can't
tell when one of them dangles. You write it down:

```cpp
// Entry holds two views, and each one can point into a different object.
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
};

// k points into a, v points into b.
[[clang::lifetimes(key = a, val = b)]]
Entry make(const std::string& a, const std::string& b);
```

Now the compiler tracks each view on its own:

```cpp
std::string_view g(const std::string& name) {
  Entry e;
  {
    std::string value = "42";
    e = make(name, value);
  }             // value is destroyed here
  return e.k;   // fine: k points into name
  return e.v;   // error: v pointed into value
}
```

It's the same idea as `struct Entry<'key, 'val>` in Rust. The compiler also checks that the body of `make`
really does what its annotation says.

If your class only holds one view, `[[gsl::Pointer]]` is enough. `std::vector`, `std::optional`,
`std::array`, `std::deque` and `std::span` of these classes are checked too. Not supported yet: maps and
sets of views, containers of containers of views, and saying one lifetime outlives another.
