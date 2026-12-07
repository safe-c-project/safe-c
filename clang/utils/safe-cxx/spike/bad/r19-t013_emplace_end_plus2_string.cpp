// expect: an insert or emplace position that is not begin(), end() or a clamped std::ranges::next
#include <cstdio>
#include <string>
#include <vector>
int main() {
  std::vector<std::string> v(3, std::string(40, 'a'));
  v.reserve(8);
  v.emplace(v.begin() + 5, 40, 'b');
  printf("%d %s\n", (int)v.size(), v[3].c_str());
}
