// expect: a hand-written copy or move assignment
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>
struct T {
  std::vector<int> d = std::vector<int>(4, 1);
  T &operator=(const T &o) {
    for (int x : o.d)
      d.push_back(x);
    return *this;
  }
  bool operator==(const T &o) const { return d.size() == o.d.size(); }
  T() = default;
  T(const T &o) : d(o.d) {}
};

int main() {
  std::vector<T> v(3);
  const T &c = v[0];
  std::for_each(v.begin(), v.end(), [&c](T &x) {
    for (int y : c.d)
      x.d.push_back(y);
  });
  std::printf("%zu\n", v[0].d.size());
}
