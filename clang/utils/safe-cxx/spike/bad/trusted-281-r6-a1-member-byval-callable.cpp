// expect: the call's copy of the callable does not live long enough
// Round 6: a trusted member or constructor takes a callable or object by value; it lends its own state to the elements and dies at return.
#include <string>
#include <vector>
class __unsafe SRef { const std::string* p_;
public: __unsafe explicit SRef(const std::string& s [[clang::lifetimebound]]) : p_(&s) {}
  __unsafe char at3() const { return (*p_)[3]; } };
// Bag hands each of its elements to a callable it takes by value, as std::ranges::for_each does.
class __unsafe Bag { std::vector<SRef> r_;
public: __unsafe explicit Bag(const std::string& s) { r_.push_back(SRef(s)); }
  template <class F> __unsafe void each(F f) { for (SRef& e : r_) f(e); }
  __unsafe char first3() const { return r_[0].at3(); } };
struct Lender { std::string t = std::string(40, 't'); void operator()(SRef& e) const { e = SRef(t); } };
int main() { std::string L(40, 'L'); Bag b(L); Lender g; b.each(g); return b.first3(); }
