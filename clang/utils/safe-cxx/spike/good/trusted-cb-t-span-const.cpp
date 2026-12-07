// trusted: span with read-only callback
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
int main() { std::vector<S> v(1); std::span<S> sp(v);
  (void)std::count_if(sp.begin(), sp.end(), [](const S& s) { return s.get() > 0; }); return 0; }
