// Only a literal is known to be NUL-terminated and static (issue #144).
// expect: a raw pointer handed to std::pair
#include <string>
#include <utility>
std::pair<std::string, int> f(const char *p) {
  return std::pair<std::string, int>{p, 1};
}
