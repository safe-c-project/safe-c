// expect: a view built from an iterator and a count or end
#include <cstdio>
#include <ranges>
#include <string>
int main() {
  std::string s = "abc";
  auto c = std::views::counted(s.begin(), 64);
  printf("%c\n", c[40]);
}
