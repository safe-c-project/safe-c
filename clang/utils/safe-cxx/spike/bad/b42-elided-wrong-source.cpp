// expect: parameter in intra-TU function should be annotated [[clang::lifetimebound]]
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>
std::string_view pick(std::string_view a, const std::string &s) { return s; }
std::string_view f() {
  std::string_view a = "x";
  return pick(a, std::string("long enough to be on the heap...."));
}
