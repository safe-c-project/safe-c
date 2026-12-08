// expect: local variable 'e' does not live long enough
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
enum E { A = 5, B };
struct [[gsl::Pointer]] ERef { const E &r; ERef(const E &x) : r(x) {} };
class __unsafe Inner {
  const E *p_;
public:
  __unsafe explicit Inner(ERef x) : p_(&x.r) {}
  __unsafe int get() const { return *p_; }
};
int main() { std::vector<Inner> v; { E e = A; v.emplace_back(e); } return v[0].get() - 5; }
