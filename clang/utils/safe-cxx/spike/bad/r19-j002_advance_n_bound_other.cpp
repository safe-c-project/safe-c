// expect: passing a reference, view or iterator variable to be changed
#include <cstdio>
#include <iterator>
#include <ranges>
#include <vector>
int main() {
  std::vector<int> v(3, 1), w(3, 2);
  auto it = v.begin();
  std::ranges::advance(it, 100, w.begin());
  for (int i = 0; i < 100; i++)
    w.push_back(i);
  printf("%d\n", *it);
}
