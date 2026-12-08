// The element is a raw pointer, not an owning std::string (issue #144).
// expect: a raw pointer handed to std::pair
#include <utility>
int f() {
  std::pair<const char *, int> p{"a", 1};
  return p.second;
}
