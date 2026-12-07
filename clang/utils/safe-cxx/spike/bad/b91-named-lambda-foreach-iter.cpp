// expect: 'it' points into 'w', which a later call may move or free before 'it' is used
#include <algorithm>
#include <ranges>
#include <vector>
void f([[clang::noescape]] const auto &g) { g(1); }
int main() {
  std::vector<int> v{3, 1, 2}, w;
  auto cmp = [&](int a) { w.clear(); };  auto it = w.begin();
  std::for_each(v.begin(), v.end(), cmp); *it = 1;
  return 0;
}
