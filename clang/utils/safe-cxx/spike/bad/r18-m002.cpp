// expect: a view built from an iterator and a count or end
#include <cstdio>
#include <ranges>
#include <vector>
int main() {
  std::vector<int> v{1, 2, 3};
  auto s = std::views::counted(v.begin(), 100);
  printf("%d\n", s[50]);
}
