// expect: local variable 'os' does not live long enough
// Round 8: a conversion temporary made inside a library build, or borrows added through an object expression that is not the variable.
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <optional>
#include <memory>
#include <utility>
// Keeps a pointer to an optional<int> object.
class __unsafe ORef {
  const std::optional<int>* p_;
public:
  __unsafe explicit ORef(const std::optional<int>& o [[clang::lifetimebound]]) : p_(&o) {}
  ORef(const ORef&) = default;
  ORef& operator=(const ORef&) = default;
  __unsafe int get() const { return p_->value_or(-1); }
};
int main() { std::optional<short> os = 5; std::vector<ORef> v; v.emplace_back(os); return v[0].get(); }
