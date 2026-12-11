// expect: 'x' points into 'p', which a later call may move or free before 'x' is used
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
int f() {
  auto p = std::make_unique<int>(1);
  int &x = *p;
  p.reset();
  return x;
}
