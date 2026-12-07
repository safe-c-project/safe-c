// expect: building a view class without its constructor
// paren aggregate init of a view class from a local that dies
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
  V v(std::string_view(""));
  {
    std::string t(40, 'x');
    v = V(t);
  }
  std::printf("%c\n", v.at5());
  return 0;
}
