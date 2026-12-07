// expect: temporary object does not live long enough
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
char f() {
  std::string_view sv = std::string("hello world, long enough");
  return sv[0];
}
