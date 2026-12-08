## What changed

The macOS package is back: 0.5.1 shipped Linux packages only, because GitHub retired the `macos-14` runner. The macOS build now runs on `macos-26`. This release also makes the Safe C++ checker stricter.

**Safe C++**
- **Five exemptions removed and one narrowed** (the places the checker skips a borrow to avoid refusing safe code). Blind rounds found most holes in exemptions, so the ones not clearly needed are gone; a few safe programs that used them are now refused. Each kept exemption and its reason is listed in `safe-c-docs/exemptions.md`.

**Gates**
- The races gate runs ThreadSanitizer with `symbolize=0` (macOS `atos` can hang on a report, which read as "no race") and matches the report kind, not any line containing "race".
