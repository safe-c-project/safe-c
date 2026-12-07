// expect: an insert or emplace position that is not begin(), end() or a clamped std::ranges::next
#include <cstdio>
#include <vector>
int main() {
  std::vector<int> v(3, 1);
  v.reserve(16);
  v.insert(v.begin() + 4, {5, 6});
  printf("%d %d\n", (int)v.size(), v[3]);
}
