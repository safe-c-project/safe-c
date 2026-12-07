// expect: 'x' points into 'v', which a later call may move or free before 'x' is used
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
int f() {
  std::vector<int> v{1};
  int &x = v[0];
  v.push_back(2);
  return x;
}
