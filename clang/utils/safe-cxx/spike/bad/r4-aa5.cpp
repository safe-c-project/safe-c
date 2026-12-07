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
    const int &r = v[0];
    v.clear();
    v.shrink_to_fit();
    return r;
  }();
};
int main() {
  S s;
  std::printf("%d\n", s.x);
}
