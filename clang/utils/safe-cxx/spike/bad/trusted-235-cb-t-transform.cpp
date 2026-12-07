// expect: local variable 'x' does not live long enough
// trusted: transform op gives borrow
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
int main() { std::vector<S> v(1); VI out(1);
  { int x = 1; std::transform(v.begin(), v.end(), out.begin(), [&](S& s) { s.set(x); return 0; }); }
  return v[0].get(); }
