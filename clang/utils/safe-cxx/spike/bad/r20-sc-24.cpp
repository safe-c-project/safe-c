// expect: stack memory associated with parameter 'n' escapes to the field 'u_' which will dangle
// Blind round 20: a scalar argument converted to a view-class constructor parameter (W(IntRef) from an int) lends its address.
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#include <vector>
#include <memory>
#include <optional>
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
class __unsafe Outer {
  std::unique_ptr<Inner> u_;
public:
  void set(int n) { u_ = std::make_unique<Inner>(n); }
  int get() const { return u_ ? u_->get() : 0; }
};
int main() { Outer o; o.set(5); return o.get() - 5; }
