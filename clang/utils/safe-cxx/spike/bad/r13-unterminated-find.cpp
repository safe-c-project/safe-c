// expect: a char array that may lack a terminator handed to a library function that may read it as a string is not allow
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>
int main() {
  const char b[8] = {'a','b','c','d','a','b','c','d'};
  std::string s = "abcdabcdq"; std::vector<std::string> v{s, s}; std::string_view sv = s; std::optional<std::string> o; int r = 0;
  r = std::find(v.begin(), v.end(), b) == v.end();
  return r;
}
