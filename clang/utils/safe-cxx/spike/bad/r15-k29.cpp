// expect: a hand-written copy or move assignment
#include <algorithm>
#include <cstdio>
#include <vector>
struct T {
  std::vector<int> v = {1, 2, 3};
  T() {}
  T(T &&o) : v(o.v) {}
  T &operator=(T &&o) {
    const int &r = o.v[0];
    v.clear();
    v.shrink_to_fit();
    std::vector<int> big(1, 77);
    int x = r;
    v = {x, 2, 3};
    return *this;
  }
};
int main() {
  std::vector<T> v(4);
  std::ranges::swap_ranges(v.begin(), v.end(), v.begin(), v.end());
  printf("%d\n", v[0].v[0]);
}
