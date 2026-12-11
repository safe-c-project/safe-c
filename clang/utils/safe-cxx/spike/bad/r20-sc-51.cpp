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
int main() { std::optional<W> o; { int n = 5; o.emplace(n); } return o ? o->get() - 5 : 0; }
