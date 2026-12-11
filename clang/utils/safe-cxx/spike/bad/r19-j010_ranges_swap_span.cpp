// expect: passing a reference, view or iterator variable to be changed
#include <concepts>
#include <cstdio>
#include <span>
#include <vector>
int main() {
  std::vector<int> keep(10, 1);
  std::span<int> a = keep;
  {
    std::vector<int> tmp(10, 2);
    std::span<int> b = tmp;
    std::ranges::swap(a, b);
  }
  printf("%d\n", a[5]);
}
