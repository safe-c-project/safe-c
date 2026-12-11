// expect: a call through a function pointer that passes or returns a borrow
#include <string>
#include <string_view>
std::string_view view(const std::string &s) { return s; }
int main() {
  std::string_view (*fp)(const std::string &) = view;
  std::string_view sv;
  {
    std::string s(40, 'x');
    sv = fp(s);
  }
  return sv[30];
}
