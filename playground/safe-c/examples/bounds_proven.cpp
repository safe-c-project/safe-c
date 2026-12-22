// Every index in a __bounds_proven function is proven at compile time, with no
// run-time check. Add 'if (i >= a.size()) return 0;' and it compiles.
#include <cstddef>
#include <span>

__bounds_proven
int get(std::span<const int> a, std::size_t i) {
  return a[i];
}
