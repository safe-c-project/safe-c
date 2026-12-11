// expect: local variable 's' does not live long enough
// Round 7: the library converts the argument to a temporary for a constructor reference parameter; the element keeps a temporary that dies with the call.
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <optional>
#include <memory>
#include <utility>
// Keeps a pointer to a string_view object (not to its characters).
class __unsafe SVRef {
  const std::string_view* p_;
public:
  __unsafe explicit SVRef(const std::string_view& v [[clang::lifetimebound]]) : p_(&v) {}
  SVRef(const SVRef&) = default;
  SVRef& operator=(const SVRef&) = default;
  __unsafe char first() const { return (*p_)[0]; }
};
int main() { std::string s(40, 'a'); std::vector<SVRef> v; v.emplace_back(s); return v[0].first(); }
