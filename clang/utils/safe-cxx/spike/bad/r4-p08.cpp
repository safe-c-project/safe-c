// expect: 'it' points into 'vv', which a later call may move or free before 'it' is used
#include <algorithm>
#include <cstdio>
#include <numeric>
#include <vector>

int main() {
  std::vector<std::vector<int>> vv(2, std::vector<int>(4, 1));
  auto it = vv[0].begin();
  std::for_each(vv.begin(), vv.end(), [](std::vector<int> &w) {
    w.clear();
    w.shrink_to_fit();
  });
  std::printf("%d\n", *it);
}
