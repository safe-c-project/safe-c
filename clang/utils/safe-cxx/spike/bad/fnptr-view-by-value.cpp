// expect: a call through a function pointer that passes or returns a borrow
// A view passed by value through a function pointer is still refused.
#include <string>
#include <string_view>
static char f(std::string_view v) { return v[0]; }
int main() {
  char (*g)(std::string_view) = f;
  std::string s(40, 'x');
  return g(s);
}
