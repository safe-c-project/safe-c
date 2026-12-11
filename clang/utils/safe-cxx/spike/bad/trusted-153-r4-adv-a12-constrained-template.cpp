// expect: local variable 'a' does not live long enough
// Built by the library from a named object of its own class, the element may still borrow it: the constructor chosen is a template, not a copy (R4 A).
#include <vector>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <utility>
class __unsafe N { const int* p_ = nullptr; int v_ = 0; public:
  __unsafe explicit N(int v) : v_(v) {}
  __unsafe N(const N& o) : p_(o.p_), v_(o.v_) {}
  template <class T> requires (sizeof(T) > 0) __unsafe N(T& from) : p_(&from.v_) {}
  __unsafe int val() const { return p_ ? *p_ : v_; } };
int main() { std::unique_ptr<N> u; { N a(5); u = std::make_unique<N>(a); } return u->val(); }
