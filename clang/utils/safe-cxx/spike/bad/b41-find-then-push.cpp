// expect: 'it' points into 'v', which a later call may move or free before 'it' is used
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>
int f() {
  std::vector<int> v{1, 2, 3};
  auto it = std::find(v.begin(), v.end(), 3);
  v.push_back(4);
  return *it;
}
