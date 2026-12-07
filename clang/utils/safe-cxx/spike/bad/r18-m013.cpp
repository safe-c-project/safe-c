// expect: a view built from an iterator and a count or end
#include <cstdio>
#include <ranges>
#include <vector>
int main() {
  std::vector<int> v{1, 2, 3};
  int t = 0;
  for (int x : std::views::counted(v.begin() + 1, 3))
    t += x;
  printf("%d\n", t);
}
