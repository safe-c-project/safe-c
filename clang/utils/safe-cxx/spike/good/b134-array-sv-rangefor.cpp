// Range-for over a std::array of views of temporary strings. C++23 (P2718) keeps
// the temporaries of the range initializer alive until the loop ends, so this is
// correct under -std=c++23; under C++20 the strings die first and the checker
// rejects it. (bad/lpc-arr-sv-temp is the same array kept in a variable.)
#include <array>
#include <cstdio>
#include <string>
#include <string_view>
std::string mk(char c) { return std::string(40, c); }
int main() {
  int n = 0;
  for (std::string_view s : std::array<std::string_view, 2>{mk('a'), mk('b')}) n += s[5];
  std::printf("%d\n", n);
  return 0;
}
