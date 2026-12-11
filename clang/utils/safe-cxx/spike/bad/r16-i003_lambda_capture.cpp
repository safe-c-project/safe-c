// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
#include <cstdio>
#include <optional>
#include <vector>
struct T {
  std::vector<int> d;
  T() = default;
  T(const T &o) : d(o.d) {
    if (o.d.size() == 1)
      throw 1;
  }
  T(T &&) = default;
  T &operator=(const T &) = default;
  T &operator=(T &&) = default;
};
struct C {
  int k = 1;
  operator int() const {
    if (k)
      throw 1;
    return 0;
  }
};
struct A {
  T t;
};
int main() {
  std::vector<int> v(40, 2);
  int &r = v[0];
  T t;
  t.d.push_back(1);
  try {
    v = std::vector<int>();
    auto l = [t] { return 0; };
  } catch (int) {
    std::vector<int> f(40, 9);
    printf("%d\n", r);
  }
}
