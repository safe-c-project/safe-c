// expect: local variable 'n' does not live long enough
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
struct [[gsl::Pointer]] W {
  IntRef r;
  W(IntRef x) : r(x) {}
  int get() const { return r.get(); }
};
int main() { std::vector<W> v; { int n = 5; v.emplace_back(n); } return v[0].get() - 5; }
