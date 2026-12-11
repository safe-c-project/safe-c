// expect: the call's copy of the callable does not live long enough
// Round 6: a trusted member or constructor takes a callable or object by value; it lends its own state to the elements and dies at return.
#include <string>
#include <vector>
class __unsafe SRef { const std::string* p_;
public: __unsafe explicit SRef(const std::string& s [[clang::lifetimebound]]) : p_(&s) {}
  __unsafe char at3() const { return (*p_)[3]; } };
// Constructor form: the callable runs on the new object's elements inside the constructor.
class __unsafe Bag { std::vector<SRef> r_;
public: template <class F> __unsafe explicit Bag(F f) { static const std::string kEmpty; r_.push_back(SRef(kEmpty)); for (SRef& e : r_) f(e); }
  __unsafe char first3() const { return r_[0].at3(); } };
int main() { Bag b([t = std::string(40, 't')](SRef& e) { e = SRef(t); }); return b.first3(); }
