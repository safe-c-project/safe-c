// Round 5: a read-only algorithm over std::as_const(v) keeps borrows into v.
#include <algorithm>
#include <utility>
#include <vector>
int main() {
  std::vector<int> v{1, 2};
  const int& e = v[0];
  std::ranges::for_each(std::as_const(v), [](const int&) {});
  return e;
}
