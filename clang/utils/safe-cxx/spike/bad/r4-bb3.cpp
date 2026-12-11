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
  W w;
  std::vector<int> v;
  v.assign(w.begin(), w.end());
  std::printf("%zu\n", v.size());
}
