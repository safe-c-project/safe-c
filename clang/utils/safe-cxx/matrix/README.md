# Member matrix

An audit of Safe C++'s lifetime verdicts on std library members. `members.json` lists every public member of 16 std types
(span, string_view, string, vector and its iterators, array, optional, map and its iterator, unique_ptr, shared_ptr, pair,
source_location, deque) that returns a reference, a pointer or a `[[gsl::Pointer]]` class, read from the libc++ headers.
Each member gets a category from the rules in `classify()` (`self`, `target`, `storage`, or `static` from `exceptions.json`),
never from the compiler, and two generated functions: an **accept** case that must compile and a **reject** case that
returns a result pointing into a local and must be refused.

```sh
bun matrix.ts            # report: counts, holes, wrong errors by cause, unknown and skipped members
bun matrix.ts --check    # gate: fails on a hole, a wrong error not in known-wrong-errors.txt, or a listed one that now passes
bun matrix.ts --refresh  # re-read members.json from the headers (diff it when libc++ changes)
```

A hole is a reject case that compiles. A wrong error is an accept case that does not. `known-wrong-errors.txt` only shrinks:
delete a line when its case starts to pass. Cases plain clang refuses are dropped as generator bugs, and a reject case
refused by an unrelated ban is reported as refused-other. `--only <text>` runs the cases whose id contains it, `--dump <dir>`
keeps the generated files, and `--cxx` (or `SAFECXX`) picks the compiler (default `build.noindex/bin/clang++`).
