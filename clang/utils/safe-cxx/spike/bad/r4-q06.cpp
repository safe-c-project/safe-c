// expect: 'it' points into 'vv', which a later call may move or free before 'it' is used
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <vector>

int main() {
  std::vector<std::vector<int>> vv(2, std::vector<int>(4, 1));
  const std::vector<int> &in = vv[0];
  for (auto &w : vv) {
    w.assign(1000, 2);
  }
  std::printf("%d\n", in[0]);
  auto it = vv[0].begin();
  for (auto &w : vv)
    w.assign(5000, 3);
  std::printf("%d\n", *it);
}
