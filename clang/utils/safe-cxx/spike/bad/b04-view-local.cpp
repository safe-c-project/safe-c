// expect: stack memory associated with local variable 's' is returned
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
std::string_view f() {
  std::string s = "x";
  std::string_view sv = s;
  return sv;
}
