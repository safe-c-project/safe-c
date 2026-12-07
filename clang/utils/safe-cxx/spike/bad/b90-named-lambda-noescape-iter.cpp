// expect: 'it' points into 'v', which a later call may move or free before 'it' is used
#include <algorithm>
#include <ranges>
#include <vector>
void f([[clang::noescape]] const auto &g) { g(1); }
int main() {
  std::vector<int> v{3, 1, 2};
  auto cmp = [&](int a) { v.clear(); };  auto it = v.begin();
  f(cmp); *it = 1;
  return 0;
}
