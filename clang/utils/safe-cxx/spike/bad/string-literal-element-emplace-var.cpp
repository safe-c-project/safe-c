// Only a literal is known to be NUL-terminated and static (issue #144).
// expect: a pointer, string literal or iterator forwarded to a constructor
#include <string>
#include <vector>
void f(const char *p) {
  std::vector<std::string> v;
  v.emplace_back(p);
}
