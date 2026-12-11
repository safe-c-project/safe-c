// expect: a parameter that is a non-const reference to a reference, pointer, view or iterator
#include <string>
#include <string_view>
void f(std::string s, std::string_view &out) { out = s; }
int main() {
  std::string_view sv;
  f(std::string(100, 'x'), sv);
  return sv[0];
}
