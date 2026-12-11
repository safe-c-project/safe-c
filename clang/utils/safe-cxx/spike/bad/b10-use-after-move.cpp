// expect: 'p' is used after it was moved from; assign it a new value first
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
  auto q = std::move(p);
  return *p;
}
