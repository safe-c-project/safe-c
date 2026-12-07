// expect: 'x' points into 'v', which a later call may move or free before 'x' is used
#include <algorithm>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <vector>
int f() {
  std::vector<int> v{1};
  int &x = v[0];
  [&] { v.push_back(2); }();
  return x;
}
