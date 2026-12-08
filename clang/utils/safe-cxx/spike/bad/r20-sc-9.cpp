// expect: local variable 'n' does not live long enough
// Blind round 20: a scalar argument converted to a view-class constructor parameter (W(IntRef) from an int) lends its address.
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#include <vector>
#include <memory>
#include <optional>
#include <functional>
#include <utility>
struct [[gsl::Pointer]] IntRef {
  const int &r;
  IntRef(const int &x) : r(x) {}
};
class __unsafe Inner {
  const int *p_;
public:
  __unsafe explicit Inner(IntRef x) : p_(&x.r) {}
  __unsafe int get() const { return *p_; }
};
int main() {
  std::unique_ptr<Inner> u;
  { int n = 5; u = std::make_unique<Inner>(n); }
  return u ? u->get() - 5 : 0;
}
