// expect: 'counted' is not allowed in Safe C++
#include <cstdio>
#include <ranges>
#include <string>
int main() {
  std::string s = "abc";
  auto c = std::views::counted(s.begin(), 64);
  printf("%c\n", c[40]);
}
