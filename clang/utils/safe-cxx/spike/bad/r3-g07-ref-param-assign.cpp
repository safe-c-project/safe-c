// expect: a parameter that is a non-const reference to a reference, pointer, view or iterator
#include <string>
#include <string_view>
void set(std::string_view &out, std::string_view in) { out = in; }
int main() {
  std::string_view sv = "l";
  {
    std::string a(100, 'x');
    set(sv, a);
  }
  return sv[0];
}
