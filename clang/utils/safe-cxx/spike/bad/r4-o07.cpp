// expect: 'it' points into 'vv', which a later call may move or free before 'it' is used
#include <array>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

int main() {
  std::vector<std::vector<int>> vv(2, std::vector<int>(4, 1));
  auto it = vv[0].begin();
  for (auto &w : vv)
    w.assign(1000, 2);
  std::printf("%d\n", *it);
}
