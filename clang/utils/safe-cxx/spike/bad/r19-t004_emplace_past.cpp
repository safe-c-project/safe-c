// expect: an insert or emplace position that is not begin(), end() or a clamped std::ranges::next
#include <cstdio>
#include <vector>
int main() {
  std::vector<int> v(3, 1);
  v.reserve(100);
  v.emplace(v.begin() + 50, 9);
  printf("%d\n", (int)v.size());
}
