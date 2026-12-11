// expect: 's' points into 'v', which a later call may move or free before 's' is used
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
  std::span<int> s = v;
  v.push_back(2);
  return s[0];
}
