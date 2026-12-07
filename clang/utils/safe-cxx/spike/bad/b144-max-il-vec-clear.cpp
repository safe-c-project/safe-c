// expect: temporary object does not live long enough
// std::max over an initializer_list of a view of a vector element; the vector is cleared
#include <algorithm>
#include <array>
#include <cstdio>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>
std::string mk(char c = 0x78) { return std::string(40, c); }
std::vector<int> mkv() { return std::vector<int>(40, 7); }
struct [[gsl::Pointer]] V {
  std::string_view s;
  char at5() const { return s[5]; }
};
struct [[gsl::Pointer]] VC {
  std::string_view s;
  VC(std::string_view s) : s(s) {}
  char at5() const { return s[5]; }
};
struct [[gsl::Pointer]] R {
  const std::string &r;
  char at5() const { return r[5]; }
};
struct [[gsl::Pointer]] SP {
  std::span<const int> s;
  int at5() const { return s[5]; }
};
int main() {
  std::vector<std::string> v(1, mk());
  std::string_view x = std::max({std::string_view(v[0])});
  v.clear();
  std::printf("%c\n", x[5]);
  return 0;
}
