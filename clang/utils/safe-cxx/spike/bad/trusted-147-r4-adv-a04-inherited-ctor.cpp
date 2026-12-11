// expect: local variable 'a' does not live long enough
// Built by the library from a named object of its own class, the element may still borrow it: the constructor chosen is a template, not a copy (R4 A).
#include <vector>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <utility>
class __unsafe B { protected: const int* p_ = nullptr; int v_ = 0; public:
  __unsafe explicit B(int v) : v_(v) {}
  __unsafe B(const B& o) : p_(o.p_), v_(o.v_) {}
  template <class T> __unsafe B(T& from) : p_(&from.v_) {}
  __unsafe int val() const { return p_ ? *p_ : v_; } };
class __unsafe N : public B { public: using B::B; __unsafe N(const N& o) : B(static_cast<const B&>(o)) {} };
int main() { std::vector<N> v; { N a(5); v.emplace_back(a); } return v[0].val(); }
