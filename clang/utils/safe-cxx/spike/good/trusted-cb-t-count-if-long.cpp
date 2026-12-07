// trusted: generic, x outlives v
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
  (void)std::count_if(v.begin(), v.end(), [&](auto& s) { s.set(x); return true; }); return v[0].get() - 1; }
