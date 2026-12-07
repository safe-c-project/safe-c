// expect: building a view class without its constructor
// A view class built by parenthesized aggregate init from a temporary string.
#include <cstdio>
#include <string>
#include <string_view>
struct [[gsl::Pointer]] V {
  std::string_view s;
  char at5() const { return s[5]; }
};
std::string mk() { return std::string(40, 'x'); }
int main() {
  V v(mk());
  std::printf("%c\n", v.at5());
  return 0;
}
