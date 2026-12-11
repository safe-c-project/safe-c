// expect: 'r' points into 'vv', which a later call may move or free before 'r' is used
#include <array>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

int main() {
  std::vector<std::vector<int>> vv(2, std::vector<int>(4, 1));
  int &r = vv[0][0];
  for (auto &w : vv) {
    std::vector<int> t;
    w.swap(t);
  }
  std::printf("%d\n", r);
}
