// Algorithms that call a by-reference lambda only before they return: the
// lambda may borrow locals (std::visit, std::min with a comparator, merge, the
// set algorithms, ...).
#include <algorithm>
#include <iterator>
#include <variant>
#include <vector>

int f(const std::vector<int> &a, const std::vector<int> &b, std::variant<int, long> v) {
  int k = 0;
  std::visit([&](auto x) { k += static_cast<int>(x); }, v);
  int m = std::min(a.at(0), b.at(0), [&](int x, int y) { ++k; return x < y; });
  int n = std::max(a.at(0), b.at(0), [&](int x, int y) { ++k; return x < y; });
  int c = std::clamp(m, 0, 10, [&](int x, int y) { ++k; return x < y; });
  std::vector<int> out;
  std::merge(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(out),
             [&](int x, int y) { ++k; return x < y; });
  std::set_union(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(out),
                 [&](int x, int y) { ++k; return x < y; });
  bool i = std::includes(a.begin(), a.end(), b.begin(), b.end(),
                         [&](int x, int y) { ++k; return x < y; });
  bool l = std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(),
                                        [&](int x, int y) { ++k; return x < y; });
  bool p = std::is_permutation(a.begin(), a.end(), b.begin(), b.end(),
                               [&](int x, int y) { ++k; return x == y; });
  return k + m + n + c + i + l + p + static_cast<int>(out.size());
}

int main() { return f({1, 2}, {2, 3}, 1) > 0 ? 0 : 1; }
