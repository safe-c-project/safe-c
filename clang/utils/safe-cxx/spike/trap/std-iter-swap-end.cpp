// iter_swap with end() dereferences past the last element: the bounded
// iterator traps (issue #146).
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> v{1, 2};
  std::iter_swap(v.begin(), v.end());
  return v[0];
}
