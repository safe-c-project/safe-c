// expect: local variable 'a' does not live long enough
// Built by the library from a named object of its own class, the element may still borrow it: the constructor chosen is a template, not a copy (R4 A).
#include <vector>
class __unsafe N {
  const int* p_ = nullptr;
  int v_ = 0;
public:
  __unsafe explicit N(int v) : v_(v) {}
  __unsafe N(const N& o) : p_(o.p_), v_(o.v_) {}
  // Not a copy constructor (a template never is): a direct construction that borrows its argument.
  template <class T> __unsafe N(T& from) : p_(&from.v_) {}
  __unsafe int val() const { return p_ ? *p_ : v_; }
};
int main() { std::vector<N> v; { N a(5); v.emplace_back(a); } return v[0].val(); }
