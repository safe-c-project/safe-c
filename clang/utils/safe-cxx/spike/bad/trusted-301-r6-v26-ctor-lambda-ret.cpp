// expect: the call's copy of the callable does not live long enough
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
class __unsafe Bag { std::vector<SRef> r_;
public: template <class F> __unsafe explicit Bag(F f) { r_.push_back(f()); }
  __unsafe char first3() const { return r_[0].at3(); } };
int main() { Bag b([t = T40] { return SRef(t); }); return b.first3(); }
