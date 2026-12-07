// expect: 'it' points into 'v', which a later call may move or free before 'it' is used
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
  auto it = v.begin();
  v.clear();
  return *it;
}
