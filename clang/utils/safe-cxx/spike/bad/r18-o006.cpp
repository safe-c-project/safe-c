// expect: 'counted' is not allowed in Safe C++
#include <cstdio>
#include <ranges>
#include <span>
#include <vector>
int main() {
  std::vector<int> v;
  v.reserve(10);
  v.push_back(1);
  auto c = std::views::counted(v.begin(), 5);
  printf("%d\n", c[3]);
}
