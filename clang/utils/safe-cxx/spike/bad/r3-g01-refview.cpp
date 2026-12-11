// expect: a non-const reference to a reference, pointer, view or iterator
#include <string>
#include <string_view>
int main() {
  std::string_view sv = "l";
  std::string_view &r = sv;
  {
    std::string a(100, 'x');
    r = a;
  }
  return sv[0];
}
