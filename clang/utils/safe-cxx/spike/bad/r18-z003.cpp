// expect: 'data' is not allowed in Safe C++
#include <algorithm>
#include <array>
#include <cstdio>
#include <iterator>
#include <ranges>
#include <span>
#include <string>
#include <vector>
int main() {
  std::vector<int> v{1, 2};
  v.pop_back();
  v.pop_back();
  int x = *std::ranges::data(v);
  printf("%d\n", x);
}
