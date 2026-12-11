// expect: a hand-written copy or move assignment
#include <algorithm>
#include <cstdio>
#include <vector>
struct T {
  std::vector<int> v = {1, 2, 3};
  T() {}
  T(const T &o) : v(o.v) {}
  T(T &&o) : v(o.v) {}
  T &operator=(const T &o) {
    const int &r = o.v[0];
    v.clear();
    v.shrink_to_fit();
    std::vector<int> big(1, 77);
    int x = r;
    v = {x, 2, 3};
    return *this;
  }
  T &operator=(T &&o) {
    const int &r = o.v[0];
    v.clear();
    v.shrink_to_fit();
    std::vector<int> big(1, 77);
    int x = r;
    v = {x, 2, 3};
    return *this;
  }
  bool operator==(const T &o) const { return v == o.v; }
};

#include <memory>
int main() {
  std::vector<std::vector<T>> vv(2, std::vector<T>(2));
  auto &a = vv[0];
  auto &b = vv[0];
  std::ranges::swap_ranges(a.begin(), a.end(), b.begin(), b.end());
}
