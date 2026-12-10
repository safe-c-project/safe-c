## What changed

A compiler crash fixed.

**Safe C and Safe C++**
- **Crash fixed (#223):** a `[[gnu::hot]]` function with a Safe C check in it (such as the divide-by-zero trap on `1 % val`) aborted the compiler at `-O1` and above with "Attributes 'hot' and 'cold' are incompatible". Apple's clang, which this fork is based on, splits cold code into separate functions by default, and the split-off function kept `hot`. It now drops it.

Everything in v0.5.6 and v0.5.7 is included. v0.5.7 has no macOS package (GitHub had no macOS runners); use this release.
