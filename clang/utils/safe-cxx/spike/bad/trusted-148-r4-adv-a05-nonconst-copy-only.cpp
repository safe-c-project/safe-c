// expect: local variable 'a' does not live long enough
// Built by the library from a named object of its own class, the element may still borrow it: the constructor chosen is a template, not a copy (R4 A).
#include <vector>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <utility>
class __unsafe B { public: int v_ = 0; __unsafe B() {} };
class __unsafe N : public B { const int* p_ = nullptr; public:
  __unsafe explicit N(int v) { v_ = v; }
  __unsafe N(N& o) : p_(o.p_) {}
  __unsafe N(const B& b) : p_(&b.v_) {}
  __unsafe int val() const { return p_ ? *p_ : v_; } };
int main() { std::vector<N> v; { const N a(5); v.emplace_back(a); } return v[0].val(); }
