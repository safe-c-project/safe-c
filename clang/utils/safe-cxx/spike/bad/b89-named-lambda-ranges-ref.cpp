// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
#include <algorithm>
#include <ranges>
#include <vector>
void f([[clang::noescape]] const auto &g) { g(1); }
int main() {
  std::vector<int> v{3, 1, 2};
  auto cmp = [&](int a) { int &r = v[0]; v.push_back(a); r = 1; };
  std::ranges::for_each(v, cmp);
  return 0;
}
