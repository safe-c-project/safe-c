// expect: 'cdata' is not allowed in Safe C++
#include <cstdio>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::vector<int> v{1, 2, 3};
  std::span<int> s = std::span<int>(v).last(0);
  int x = *std::ranges::cdata(s);
  printf("%d\n", x);
}
