// expect: 'r' points into 'vv', which a later call may move or free before 'r' is used
#include <algorithm>
#include <cstdio>
#include <numeric>
#include <vector>

int main() {
  std::vector<std::vector<int>> vv(2, std::vector<int>(4, 1));
  int &r = vv[0][0];
  std::for_each(vv.begin(), vv.end(),
                [](std::vector<int> &w) { w.assign(1000, 2); });
  std::printf("%d\n", r);
}
