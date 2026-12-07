// expect: a static that holds a pointer or reference to something other than a static const table, a string literal or null
#include <string>
#include <string_view>
int main() {
  auto f = [](std::string_view in) {
    static const std::string_view s = in;
    return s[0];
  };
  {
    std::string a(100, 'x');
    f(a);
  }
  std::string b(100, 'y');
  return f(b);
}
