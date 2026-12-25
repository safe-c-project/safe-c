# Trust model

Code is either checked by the compiler or trusted by you, the same split as safe and `unsafe` code in Rust.

| | Safe C | Safe C++ | Rust |
|---|---|---|---|
| **Checked** | files compiled with `-fsafe-c` | files compiled with `-fsafe-cxx` | safe code |
| **Trusted code you write** | `__unsafe` blocks and functions | `__unsafe` functions and classes | `unsafe` blocks |
| **Trusted libraries** | the C library, headers with a [types file](types.md), `safe-c-std` | the standard library, `safe::`, [annotated library headers](libraries-cxx.md) | the standard library's internals, FFI |
| **Contract** | a function's declaration and its [annotations](annotations.md) | a function's declaration and its [annotations](annotations-cxx.md) | a function's signature and lifetimes |

If the trusted code keeps its contracts, checked code follows all 11 [memory safety rules](memory-safety.md). The
compiler checks every call against the contract. It can't check that a trusted body does what its declaration says.

For example, this contract is wrong, and the bug is in `first`, not in its callers:

```c
// wrong: "_Owned" tells the caller to free the result, but it still belongs to the list
__unsafe int *_Owned first(int *list) {
  return list;
}
```

## Who checks what

| Code | Who is responsible |
|---|---|
| Checked code | the compiler |
| The trusted code we ship | us: a broken contract there is our bug |
| The trusted code you write or include | you: keep it small, and review it |

To list the trusted code in a build, use `clang -Rsafe-c-unsafe` for C, or search for `__unsafe` in C++.
[Trusted code in Safe C](trusted-c.md) and [Trusted code in Safe C++](safe-cxx-trusted.md) show how to write it.

## What we change when safe code is refused

The compiler refuses what it can't prove, so it also refuses some correct code. We use the same test for every request,
including our own.

| Request | Answer |
|---|---|
| The compiler crashes, or gives a wrong or confusing error | We fix it |
| It accepts a memory error | We fix it first |
| It accepts one spelling and refuses another, such as `memset(v, 0, n)` and `memset((v), 0, n)` | We fix it |
| It doesn't know a standard library function that the current rules can check | We add it |
| A safe type is missing from `safe::`, and Rust has one like it, such as `Mutex<T>` | We add it, as long as it doesn't need a new rule |
| It would take a looser rule, an exception, or more trusted code | We usually say no, and show a rewrite that compiles today |

Each new rule or exception is a new place for holes, which is why the last row is strict.
