// expect: 'r' points into 'vv', which a later call may move or free before 'r' is used
#include <span>
#include <vector>
void f(const std::span<std::vector<int>> &s) {
  s[0].clear();
  s[0].shrink_to_fit();
}
int main() {
  std::vector<std::vector<int>> vv(2, std::vector<int>(4, 1));
  std::span<std::vector<int>> sp(vv);
  int &r = vv[0][0];
  f(sp);
  return r;
}
