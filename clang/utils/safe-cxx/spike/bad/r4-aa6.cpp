// expect: capturing 'this' in a non-const method
#include <algorithm>
#include <cstdio>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

struct S {
  std::vector<int> v = std::vector<int>(4, 1);
  int x = [this] {
    std::vector<int> &w = v;
    for (int &e : w)
      if (e == 1)
        v.assign(1000, 2);
    return 0;
  }();
};
int main() {
  S s;
  std::printf("%d\n", s.x);
}
