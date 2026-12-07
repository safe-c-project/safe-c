// expect: a callable that may give borrows to the __unsafe class elements of a span, a reference or an iterator range other than X.begin(), X.end() on a container variable
// trusted: span iterators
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
  { int x = 1; std::for_each(sp.begin(), sp.end(), [&](S& s) { s.set(x); }); }
  return v[0].get(); }
