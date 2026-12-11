// expect: 'counted' is not allowed in Safe C++
#include <cstdio>
#include <ranges>
#include <span>
#include <vector>
int main() {
  std::vector<int> v{1, 2, 3};
  std::span<int> c = std::views::counted(v.begin(), 10);
  printf("%d\n", c.back());
}
