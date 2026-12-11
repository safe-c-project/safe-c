// expect: a projection taking a writable reference
// Same self-compare, but the comparator is std::ranges::less and the projection
// rebuilds the element: proj(*m) dangles once proj(*m) runs again.
#include <algorithm>
#include <cstdio>
#include <functional>
#include <vector>
int main() {
  std::vector<std::vector<int>> v(9, std::vector<int>(4, 1));
  std::ranges::nth_element(v.begin(), v.begin() + 4, v.end(),
                           std::ranges::less{},
                           [](std::vector<int> &e) -> int & {
                             e.clear();
                             e.shrink_to_fit();
                             e.assign(4, 2);
                             return e.at(0);
                           });
  printf("%d\n", v[0][0]);
}
