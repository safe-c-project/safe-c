// expect: local variable 'sv' does not live long enough
// Round 7: the library converts the argument to a temporary for a constructor reference parameter; the element keeps a temporary that dies with the call.
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <optional>
#include <memory>
#include <utility>
struct [[gsl::Pointer]] SV2 { std::string_view v; SV2(std::string_view x) : v(x) {} };
class __unsafe TV { const SV2* p_; public:
  __unsafe explicit TV(const SV2& x [[clang::lifetimebound]]) : p_(&x) {}
  TV(const TV&) = default; TV& operator=(const TV&) = default;
  __unsafe char first() const { return p_->v[0]; } };
int main() { std::string s(40, 'a'); std::string_view sv = s; std::vector<TV> v; v.emplace_back(sv); return v[0].first(); }
