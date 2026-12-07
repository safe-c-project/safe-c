// expect: a hand-written copy or move assignment
#include <algorithm>
#include <cstdio>
#include <variant>
#include <vector>
struct T {
  std::vector<int> d = std::vector<int>(4, 1);
  T &operator=(const T &o) {
    for (int x : o.d)
      d.push_back(x);
    return *this;
  }
  T() = default;
  T(const T &o) : d(o.d) {}
};
struct W {
  std::vector<int> a = std::vector<int>(8, 1);
  std::vector<int> b = std::vector<int>(8, 2);
  auto begin() const { return a.begin(); }
  auto end() const { return b.end(); }
};

int main() {
  std::vector<T> v(3);
  std::ranges::fill(v.begin(), v.end(), v[0]);
  std::printf("%zu\n", v[0].d.size());
}
