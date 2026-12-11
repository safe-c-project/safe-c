// expect: temporary object does not live long enough
// Round 6 follow-up: a scalar handed to a library build lends its temporary when a constructor can take it by reference.
#include <string>
#include <string_view>
#include <vector>
#include <functional>
#include <utility>
class __unsafe SRef { const std::string* p_;
public: __unsafe explicit SRef(const std::string& s [[clang::lifetimebound]]) : p_(&s) {}
  __unsafe char at3() const { return (*p_)[3]; } };
#define T40 std::string(40, 't')
class __unsafe IB { protected: const int* p_;
public: __unsafe explicit IB(const int& x) : p_(&x) {} };
class __unsafe IR : public IB { public: using IB::IB; __unsafe int get() const { return *p_; } };
int main() { std::vector<IR> v; v.emplace_back(3); return v[0].get(); }
