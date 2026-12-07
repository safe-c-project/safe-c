// expect: an insert or emplace position that is not begin(), end() or a clamped std::ranges::next
#include <cstdio>
#include <vector>
int main() {
  std::vector<long> v(2, 1);
  v.reserve(4);
  v.emplace(v.end() + 2, 0x4141414141L);
  printf("%d\n", (int)v.size());
  long s = 0;
  for (long x : v)
    s += x;
  printf("%ld\n", s);
}
