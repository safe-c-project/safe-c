// expect: 'r' points into 'a', which a later call may move or free before 'r' is used
#include <array>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

int main() {
  std::array<std::vector<int>, 2> a;
  a[0].assign(4, 1);
  int &r = a[0][0];
  for (auto &w : a)
    w.assign(1000, 2);
  std::printf("%d\n", r);
}
