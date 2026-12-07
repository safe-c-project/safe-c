// expect: 'sv' points into 's', which a later call may move or free before 'sv' is used
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
char f() {
  std::string s = "abc";
  std::string_view sv = s;
  s += std::string(100, 'x');
  return sv[0];
}
