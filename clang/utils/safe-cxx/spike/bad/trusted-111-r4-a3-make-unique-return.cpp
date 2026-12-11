// expect: stack memory associated with local variable 'a' is returned
// Built by the library from a named object of its own class, the element may still borrow it: the constructor chosen is a template, not a copy (R4 A).
#include <memory>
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
std::unique_ptr<N> mk() { N a(5); return std::make_unique<N>(a); }
int main() { return mk()->val(); }
