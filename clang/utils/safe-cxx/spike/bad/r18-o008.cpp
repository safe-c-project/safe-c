// expect: 'counted' is not allowed in Safe C++
#include <cstdio>
#include <ranges>
#include <span>
#include <vector>
int main() {
  std::vector<int> v{1, 2, 3};
  auto c = std::views::counted(v.end(), 1);
  printf("%d\n", c[0]);
}
