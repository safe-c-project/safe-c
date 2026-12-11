## What changed

- `std::ranges` algorithms that are not on the library list are now refused, like their `std::` versions. Before, any of them compiled, and `std::ranges::destroy(v)` could free memory twice (#232).
- Allowed: `std::find_end`, `std::find_first_of`, four-iterator `std::is_permutation`, `std::make_heap`, `std::is_heap` (#231).
- No crash on a class with `using enum` (#225).
- `NULL` is accepted where `nullptr` is (#226).
- An error about a C array passed to a std algorithm no longer names libc++ internals; it suggests `std::array` or `std::span` (#227).
- Allowed: `std::cmp_not_equal`, `cmp_greater`, `cmp_less_equal`, `cmp_greater_equal`, `std::to_integer`, `std::bad_weak_ptr` (#228).

## Upgrading

Code calling an unlisted `std::ranges` algorithm (`ranges::counted`, `ranges::data`, `ranges::destroy`) now gets an error. Use a listed alternative, or call it from a file that is not Safe C++.
