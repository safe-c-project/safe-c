// expect: a parameter that is a non-const reference to a reference, pointer, view or iterator
#include <string>
#include <string_view>
void f(std::string_view &out, const std::string &s) { out = s; }
int main() {
  std::string_view sv;
  {
    std::string a(100, 'x');
    f(sv, a);
  }
  return sv[0];
}
