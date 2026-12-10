// expect: 'data' is not allowed in Safe C++
#include <cstdio>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::vector<int> v{1, 2, 3};
  std::span<int> s = std::span<int>(v).subspan(3);
  int x = *std::ranges::data(s);
  printf("%d\n", x);
}
