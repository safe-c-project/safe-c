// expect: the call's copy of the argument does not live long enough
// Round 6 follow-up: a by-value parameter of an __unsafe class's member is a copy that dies at return; what it lends to the object or the result ends there.
#include <string>
#include <string_view>
#include <vector>
#include <functional>
#include <utility>
class __unsafe SRef { const std::string* p_;
public: __unsafe explicit SRef(const std::string& s [[clang::lifetimebound]]) : p_(&s) {}
  __unsafe char at3() const { return (*p_)[3]; } };
#define T40 std::string(40, 't')
template <class T> class __unsafe TBag { std::vector<T> r_;
public: __unsafe explicit TBag(const std::string& s) { r_.push_back(T(s)); }
  template <class S> __unsafe void fill(S src) { for (T& e : r_) src.lendTo(e); }
  __unsafe char first3() const { return r_[0].at3(); } };
struct Src { std::string t = T40; void lendTo(SRef& e) const { e = SRef(t); } };
int main() { std::string L(40, 'L'); TBag<SRef> b(L); b.fill(Src{}); return b.first3(); }
