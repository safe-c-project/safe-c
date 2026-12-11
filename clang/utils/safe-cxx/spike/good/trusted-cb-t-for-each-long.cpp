// trusted: x outlives v
#include <algorithm>
#include <array>
#include <functional>
#include <ranges>
#include <span>
#include <vector>
class __unsafe S {
  const int* p;
public:
  __unsafe S() : p(nullptr) {}
  __unsafe void set(const int& x) { p = &x; }
  __unsafe int get() const { return p ? *p : -1; }
};
using VI = std::vector<int>;
using VV = std::vector<VI>;
int main() { int x = 1; std::vector<S> v(1);
  std::for_each(v.begin(), v.end(), [&](S& s) { s.set(x); }); return v[0].get() - 1; }
