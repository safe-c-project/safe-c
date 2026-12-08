// expect: local variable 'nums' does not live long enough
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
int main() { std::vector<Inner> v; { std::vector<int> nums(4, 5); v.emplace_back(nums[0]); } return v[0].get() - 5; }
