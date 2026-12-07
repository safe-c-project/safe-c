// expect: a view built from an iterator and a count or end
#include <cstdio>
#include <ranges>
#include <span>
#include <vector>
int main() {
  std::vector<int> v{1, 2, 3};
  auto c = std::views::counted(v.begin(), 4);
  c[3] = 99;
  printf("%d\n", v[0]);
}
