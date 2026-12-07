// expect: passing a reference, view or iterator variable to be changed
#include <cstdio>
#include <iterator>
#include <ranges>
#include <vector>
int main() {
  std::vector<int> v(3, 1);
  auto it = v.begin();
  {
    std::vector<int> w(3, 2);
    std::ranges::advance(it, w.begin());
  }
  printf("%d\n", *it);
}
