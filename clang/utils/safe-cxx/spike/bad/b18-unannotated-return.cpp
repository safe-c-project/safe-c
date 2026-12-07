// expect: 'x' points into 'v', which a later call may move or free before 'x' is used
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
int &get(std::vector<int> &v) { return v[0]; }
int f() {
  std::vector<int> v{1};
  int &x = get(v);
  v.push_back(1);
  return x;
}
