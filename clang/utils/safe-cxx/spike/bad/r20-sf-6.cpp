// expect: 'items' points into 'nums', which a later call may move or free before 'items' is used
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
  int get() const { return r; }
};
class __unsafe Inner {
  const int *p_;
public:
  __unsafe explicit Inner(IntRef x) : p_(&x.r) {}
  __unsafe int get() const { return *p_; }
};
int main() { std::vector<int> nums(1, 7); std::vector<Inner> items; items.emplace_back(nums[0]); for (int i = 0; i < 20; i++) nums.push_back(i); return items[0].get() - 7; }
