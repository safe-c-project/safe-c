# Trusted code in Safe C

Trusted code is code the compiler doesn't check. You vouch for it, so keep it small.

| Trusted | How to write it | What is still checked |
|---|---|---|
| A few lines | `__unsafe { ... }` | ownership: a double free inside the block is still an error |
| A function | `__unsafe int f(...) { ... }` | nothing in its body; callers are held to its signature |
| A header that isn't ported yet | `#pragma clang safe_c legacy` at its top | calls to its functions, unless they come from `__unsafe` code |
| A library's header | [a types file](types.md) | callers, against the types you give it |

Calling a library that was built without Safe C? See [Linking with other code](linking.md).

`clang -Rsafe-c-unsafe` lists every trusted place in a build.

## Example

```c
int peek(const int *_Unchecked p) {
  return *p;               // error: only trusted code may read through an _Unchecked pointer
}

int peek_trusted(const int *_Unchecked p) {
  __unsafe { return *p; }  // accepted: you vouch that p is valid
}
```

## Prefer a block to a function

If a function is annotated `__unsafe` but its body would pass the ownership checks, the compiler warns (`-Wunused-unsafe`).
Put only the lines that need it in a block, so later edits to the rest stay checked.

Only an `__unsafe` function may:

- be called with arguments to `...`
- have an `_Empties` owner out parameter and a body
- be a signal handler that calls more than `write` and `_exit`
