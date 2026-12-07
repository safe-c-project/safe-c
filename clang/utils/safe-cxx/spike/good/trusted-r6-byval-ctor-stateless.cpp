// Round 6 follow-up: a by-value argument that cannot lend its own state leaves the object usable after the call.
#include <string>
#include <string_view>
#include <vector>
#include <functional>
#include <utility>
class __unsafe SRef { const std::string* p_;
public: __unsafe explicit SRef(const std::string& s [[clang::lifetimebound]]) : p_(&s) {}
  __unsafe char at3() const { return (*p_)[3]; } };
#define T40 std::string(40, 't')
class __unsafe Bag { std::vector<int> d_{1};
public: template <class F> __unsafe explicit Bag(F f) { for (int& e : d_) f(e); }
  __unsafe int first() const { return d_[0]; } };
int main() { Bag b([](int& e) { e = 5; }); return b.first() - 5; }
