// expect: temporary object does not live long enough
// A std::array of views of temporary strings kept in a variable: the strings
// die at the end of the declaration, before the loop reads them.
#include <array>
#include <cstdio>
#include <string>
#include <string_view>
std::string mk(char c) { return std::string(40, c); }
int main() {
  int n = 0;
  std::array<std::string_view, 2> a{mk('a'), mk('b')};
  for (std::string_view s : a)
    n += s[5];
  std::printf("%d\n", n);
  return 0;
}
