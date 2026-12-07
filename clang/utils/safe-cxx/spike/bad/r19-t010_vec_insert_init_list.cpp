// expect: an insert or emplace position that is not begin(), end() or a clamped std::ranges::next
#include <cstdio>
#include <vector>
int main() {
  std::vector<int> v(3, 1);
  v.reserve(200);
  v.insert(v.begin() + 20, {1, 2, 3});
  printf("%d\n", (int)v.size());
}
