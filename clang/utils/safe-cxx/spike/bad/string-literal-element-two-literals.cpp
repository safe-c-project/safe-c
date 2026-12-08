// Two literals for one std::string element are string(first, last) over two
// unrelated arrays (issue #144).
// expect: a pointer, string literal or iterator forwarded to a constructor
#include <string>
#include <vector>
void f() {
  std::vector<std::string> v;
  v.emplace_back("abc", "def");
}
