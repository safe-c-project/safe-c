// expect: stack memory associated with local variable 'n' is returned
// Blind round 20: a scalar argument converted to a view-class constructor parameter (W(IntRef) from an int) lends its address.
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#include <vector>
#include <deque>
#include <memory>
#include <optional>
#include <utility>
struct [[gsl::Pointer]] IntRef {
  const int &r;
  IntRef(const int &x) : r(x) {}
  int get() const { return r; }
};
struct [[gsl::Pointer]] W {
  IntRef r;
  explicit W(IntRef x) : r(x) {}
  int get() const { return r.get(); }
};
class __unsafe Inner {
  const int *p_;
public:
  __unsafe Inner() : p_(nullptr) {}
  __unsafe explicit Inner(IntRef x) : p_(&x.r) {}
  __unsafe void rebind(IntRef x) { p_ = &x.r; }
  __unsafe int get() const { return p_ ? *p_ : 5; }
};
static std::vector<W> mk() { std::vector<W> v; int n = 7; v.emplace_back(n); return v; }
int main() { auto v = mk(); return v[0].get() - 7; }
