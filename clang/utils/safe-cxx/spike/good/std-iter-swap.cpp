// std::iter_swap on bounds-checked container iterators (issue #146).
#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>
void a(std::vector<int>& v) { if (v.size() >= 2) std::iter_swap(v.begin(), v.begin() + 1); }
void b(std::vector<std::string>& v, std::size_t i, std::size_t j) {
  if (i < v.size() && j < v.size() && i != j)
    std::iter_swap(v.begin() + static_cast<std::ptrdiff_t>(i), v.begin() + static_cast<std::ptrdiff_t>(j));
}

void swap_distinct_vectors(std::vector<int> &a, std::vector<int> &b) {
  if (!a.empty() && !b.empty())
    std::swap(a[0], b[0]);
}

int main() {
  std::vector<int> v{1, 2};
  a(v);
  return v[0] == 2 ? 0 : 1;
}
