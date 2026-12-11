// expect: a static that holds a pointer or reference to something other than a static const table, a string literal or null
#include <string>
#include <string_view>
std::string_view first(std::string_view in) {
  static const std::string_view f = in;
  return f;
}
int main() {
  {
    std::string a(100, 'x');
    first(a);
  }
  std::string b(100, 'y');
  std::string_view sv = first(b);
  return sv[0];
}
