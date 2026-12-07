// expect: 'x' points into 'vv', which a later call may move or free before 'x' is used
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>
int f() {
  std::vector<std::vector<int>> vv{{1}};
  int &x = vv[0][0];
  vv[0].push_back(2);
  return x;
}
