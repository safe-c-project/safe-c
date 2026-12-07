// expect: 'r' points into 'vv', which a later call may move or free before 'r' is used
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <vector>

void f(std::vector<int> &w) { w.assign(1000, 2); }
int main() {
  std::vector<std::vector<int>> vv(2, std::vector<int>(4, 1));
  int &r = vv[0][0];
  for (auto &w : vv)
    f(w);
  std::printf("%d\n", r);
}
