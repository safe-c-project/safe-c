// expect: an insert or emplace position that is not begin(), end() or a clamped std::ranges::next
#include <cstdio>
#include <string>
#include <vector>
int main() {
  std::vector<std::string> v(3, std::string(40, 'a'));
  v.reserve(8);
  v.insert(v.begin() + 4, std::string(40, 'z'));
  printf("%d\n", (int)v.size());
  for (const auto &s : v)
    printf("%s\n", s.c_str());
}
