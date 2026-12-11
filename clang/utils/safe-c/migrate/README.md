# safec-migrate

Adds Safe C annotations to unmodified C source, from facts found on ClangIR.

```
bun clang/utils/safe-c/migrate/migrate.ts [clang flags] file.c...
bun clang/utils/safe-c/migrate/migrate.ts -p build/     # compile_commands.json
```

It edits the files in place (commit or copy them first) and prints each edit.
The annotated code still builds with gcc and plain clang: a 3-line
`#ifndef __counted_by` fallback is added to every edited file.

## What it infers today

`__counted_by(N)` on a pointer parameter or struct field when every element
access is proven below one bound:

- a constant: `p[0] | p[1] << 8 | p[2] << 16 | p[3] << 24` gives 4, and
  `for (i = 0; i < 16; i++) p[i]` gives 16;
- an integer parameter never assigned: `for (i = 0; i < n; i++) p[i]` gives
  `__counted_by(n)`;
- for a field, a sibling field: `for (i = 0; i < b->len; i++) b->p[i]` gives
  `unsigned char *__counted_by(len) p;`.

Proofs come from loop conditions, if/else branches, `&&`, and an earlier
`if (...) return/break/continue`, with nothing between the check and the
access storing to what the check read. `i + 1 < n` bounds `p[i]` and
`p[i + 1]`. Counts are carried up through callers (`f(q, m)` calling
`sum(p, n)` gives `q` the count `m`), across files.

Left alone: functions used as pointers, parameters passed to code outside the
given files, parameters declared as arrays, pointers that are offset and kept,
and any count a call cannot meet. A call passing a smaller array than a
constant index the callee uses is printed as `possible bug:`.

Every result is checked by the compiler: all files are compiled under
`-fsafe-c` before and after, and an annotation behind any new error is taken
back and the rest solved again (`--no-verify` skips this).

## How it works

1. `clang -fsyntax-only -mllvm -safe-c-infer-bounds` builds ClangIR for the
   plain C file and prints facts (`SafeCInferBounds.cpp`; the format is
   documented at the top of that file).
2. `migrate.ts` solves the facts across all files, writes the annotations,
   and runs the compiler check.

## Results

The 17 projects of the census (`safe-c-notes/census`), whole, unmodified:

| Project | Annotations | Safe C errors | New errors |
|---|---|---|---|
| BearSSL | 203 | 16,949 → 12,741 (−25%) | 0 |
| ffmpeg (libavutil + mov) | 24 | 9,187 → 8,997 (−2%) | 0 |
| openzl | 48 | 75,819 → 75,787 | 0 |
| redis (7 files) | 11 | 1,275 → 1,267 | 0 |
| lua | 3 | 4,477 → 4,467 | 0 |
| expat | 4 | 2,613 → 2,606 | 0 |
| zstd | 2 | 6,557 → 6,552 | 0 |
| sds | 8 | 162 → 158 | 0 |
| zlib | 1 | 818 → 817 | 0 |
| inih, parson, stb_image, cmark, libyaml, llhttp, lz4, sqlite | 0 | unchanged | 0 |
| **All 17** | **304** | **134,243 → 129,778 (−3.3%)** | **0** |

Plain builds: the same files compile with plain clang before and after, in every project.

## Next

Pointer walks: most remaining errors in lz4, zstd and sqlite are pointer
arithmetic (`ip++`, `ip + n`, `while (ip < iend)`), not indexing. A
parameter whose end is computed as `p + n` is a buffer of n elements.
