// expect: 'counted' is not allowed in Safe C++
#include <cstdio>
#include <ranges>
#include <vector>
int main() {
  std::vector<int> v{1, 2, 3};
  auto s = std::views::counted(v.begin(), 100);
  printf("%d\n", s[50]);
}
