// expect: building a view class without its constructor
// paren aggregate init of a view class holding an iterator, then the vector grows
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
  std::vector<int> vec(4, 7);
  I i(vec.begin());
  for (int k = 0; k < 64; ++k) vec.push_back(k);
  std::printf("%d\n", i.get());
  return 0;
}
