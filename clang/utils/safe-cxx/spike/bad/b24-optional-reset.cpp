// expect: 'x' points into 'o', which a later call may move or free before 'x' is used
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
int f() {
  std::optional<int> o = 1;
  int &x = *o;
  o.reset();
  return x;
}
