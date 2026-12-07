// expect: stack memory associated with local variable 's' is returned
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
const char *f() {
  std::string s = "hi";
  return s.c_str();
}
