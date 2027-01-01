# Safe C and Fil-C

[Back to the README](../README.md)

[Fil-C](https://fil-c.org) and Safe C both make C and C++ memory safe. They come at it from opposite directions, and they
can be used together.

- **Fil-C checks when the program runs.** Existing code compiles mostly unchanged. Every pointer carries a capability,
  a garbage collector owns memory, and a violation panics instead of corrupting memory. It runs up to about 4x slower,
  and every library, libc included, is rebuilt with Fil-C.
- **Safe C and Safe C++ check when the program compiles.** You annotate C, or keep to a subset of C++, and the compiler
  refuses what it can't prove. Only bounds checks are left for run time. Safe files link with any C or C++ code and
  stock libc.

Fil-C fits a large program you want to run safely without touching it. Safe C fits code you maintain.

Think of a building. Safe C is the inspector who won't approve the blueprint, so the fault is never built. Fil-C is a
sprinkler and a fire door in every room: the fire starts, and it is put out in that room. Hardened libc++ by itself is
smoke detectors in the hallways: cheap, and only in the shared parts.

[What each one catches](#what-each-one-catches) · [Using them together](#using-them-together) · [How each finds a pointer's bounds](#how-each-finds-a-pointers-bounds)

## What each one catches

The last column is hardened libc++ used with an ordinary compiler. It is also one part of Safe C++, which
[fixes which of its checks are on](bounds.md#which-libc-checks-are-on).

| Bug | Safe C / Safe C++ | Fil-C | Hardened libc++ alone |
|---|---|---|---|
| Index past the end of an array or allocation | compile error where proven, else stopped at run time | stopped at run time | stopped in library containers; raw pointers and C arrays unchecked |
| Index past one field into the next field of the same object | stopped at run time | **not caught**: its bounds are the whole allocation's | stopped for `std::array` and other containers; C arrays unchecked |
| Use after free, double free | compile error | stopped at run time | not checked |
| Dangling reference or iterator | compile error | stopped when the freed memory is accessed | not checked |
| Null dereference | compile error | stopped at run time | not checked in the fast mode |
| Uninitialized read | compile error | reads zero: memory starts zeroed | not checked |
| Data race | compile error | allowed, and can't corrupt a pointer | not checked |
| Bug inside `__unsafe` code or a library built with another compiler | **not caught** | stopped at run time: there is no `__unsafe`, and every library is rebuilt | not checked |

Two rows differ in a way that matters:

- **Inside one object, Fil-C doesn't check.** Its bounds are the whole allocation's. With
  `struct S { char name[8]; int admin; }`, the write `s->name[9] = 'A'` runs to the end under Fil-C 0.687 and `admin` is
  changed. Safe C stops at the write with `Bounds check failed: indexing above upper bound in 's.name[i]'`.
- **Inside `__unsafe`, Safe C doesn't check.** Neither does it check a library built with another compiler. Fil-C doesn't
  have `__unsafe` and rebuilds every library, so it stops a bug there.

## Using them together

Safe C code is ordinary C, so Fil-C compiles it. Safe C then finds bugs before the program ships, and Fil-C stops what is
left in `__unsafe` code and in libraries, at the cost of Fil-C's speed.

## How each finds a pointer's bounds

Both check an index against a pointer's bounds. They differ in how they find those bounds, and in when they can check:

- **[Fil-C](https://fil-c.org/invisicaps) keeps the bounds with the object.** It looks them up when the program runs, and
  always checks then.
- **Safe C keeps them in the pointer's declared type.** `__counted_by(n)` tells the compiler that the count is in `n`. The
  value of `n` is usually only known when the program runs, so the index is checked then by default. In a
  `__bounds_proven` function it is proven at compile time instead.

| | Fil-C (InvisiCaps) | Safe C |
|---|---|---|
| Pointer in a local variable | address and `lower`; the upper bound is in the object's header | address, upper and lower bound: a [wide pointer](bounds.md#say-what-a-pointer-points-to) |
| Pointer stored in memory | 8 bytes, with its `lower` in a separate aux allocation | 8 bytes, and **no bounds are stored for it** |
| Bounds of a pointer loaded from memory | read from the aux allocation | the field's type: `__counted_by(n)` reads `n` from the same struct, and no annotation means one object |
| When an index is checked | at run time | at run time by default, or proven at compile time |
| Object header | on every object | none: `malloc` returns ordinary memory |
| Integer turned into a pointer | allowed, and traps when used without a valid `lower` | compile error outside `__unsafe` |
| Use after free | stops the program | compile error |
| What you change | little or nothing: ordinary C is recompiled | the source: annotations, and code the checker can't follow |
| Linking with ordinary C libraries | they must be built with Fil-C | works, and their pointers and counts are trusted |

### Loading a pointer from memory

`v = b->data` is where the two differ most. Safe C reads two ordinary fields, and the type says that one is the count of
the other. [Open in the Safe C playground](https://safe-c-project.github.io/playground/#lang=c&code=d.TY1LCsJAEET3c4oSN0lQcR_1CHoAkSbziQ6EDsz0RFS8u5NEwV1R1f3e0rPpknXYRbHWtZvbQUUJyQh0avFSQPRPRwKuc_YsqOh0Z2dBx9R1je4ciEyfWJwl_aA-EOeh4BK2kaZW71qNb1cnhek5Cv74lV79-L6cbPPJ5Bmwh14fZkp2tygWQ4ngJAXGduy-eTj7SxapDw)

```c
struct buf {
  size_t n;
  int *_Owned _Nullable __counted_by_or_null(n) data;  // 8 bytes in memory
};
```

```c
int get(const struct buf *b,      │   get:
        size_t i) {               │
  // address, from the field      │
  const int *v = b->data;         │ * cbz  x0, panic
                                  │   ldr  x8, [x0, #8]
  if (!v) return 0;               │   cbz  x8, return_0
  // bounds, from the count field │
  return v[i];                    │ * ldr  x9, [x0]
                                  │ * cmp  x1, x9
                                  │ * b.ge panic
                                  │ * tbnz x1, #63, panic
                                  │   ldr  w0, [x8, x1, lsl #2]
}                                 │   ret
                                  │ * panic: bl safec_panic_at
```

`v` is a wide pointer in the source, but the optimizer keeps only the parts it needs: one address and one count, each in a
register.

**Why the count can be trusted:** the compiler refuses code that changes `n` without `data`, or that stores a pointer to
fewer than `n` elements without a check. So the pair is correct whenever it is loaded:

```text
error: assignment to 'b->n' requires corresponding assignment to ... 'b->data'
```

**Common misconceptions:**

- **"Safe C pointers aren't tuples."** Local ones are, when the code needs their bounds. Stored ones aren't.
- **"Every pointer costs 24 bytes."** Only a local can, and an optimized build usually keeps less. Structs, arrays of
  pointers and calls use 8 bytes.
- **"Bounds must be stored with each pointer in memory."** The type holds them, so a pointer whose bounds the type can't
  describe is refused.
