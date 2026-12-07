// expect: local variable 't' does not live long enough
// std::array element of a view copied out, the string dies
#include <array>
#include <cstdio>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#include <tuple>
std::string mk(char c = 0x78) { return std::string(40, c); }
std::vector<int> mkv() { return std::vector<int>(40, 7); }
struct [[gsl::Pointer]] V {
  std::string_view s;
  char at5() const { return s[5]; }
};
struct [[gsl::Pointer]] R {
  const std::string &r;
  char at5() const { return r[5]; }
};
struct [[gsl::Pointer]] I {
  std::vector<int>::iterator it;
  int get() const { return *it; }
};

int main() {
  std::string_view x;
  {
    std::string t(40, 'x');
    x = std::array<std::string_view, 1>{t}[0];
  }
  std::printf("%c\n", x[5]);
  return 0;
}
