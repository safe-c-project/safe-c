## What changed

Clearer errors: refusals for string literals, statics and pointer-plus-length calls now say what to write instead.

**Safe C++**
- `s.compare(pos, n, "lit")` and `s.replace(pos, n, "lit")`: "pass the literal as std::string_view(\"...\")".
- A literal passed to a `std::map`, `std::set` or their unordered versions: "wrap the literal: std::string(\"key\"), or std::string_view(\"key\") for a map or set with std::less<>". For `std::optional` and others: "wrap the literal: std::string(\"...\")".
- `read`/`write` with a length: the `x.data(), x.size()` rule now says "with no cast".
- A static or global that holds a view: names the fix, `static constexpr std::string_view k = "..."` where it is declared.

Everything in v0.5.6 is included.
