// expect: local variable 's' does not live long enough
// Round 7: a container gains borrows through an object expression that is not its variable (?:, comma, cast, std::forward); they go to every object it may denote.
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <optional>
#include <memory>
#include <utility>
#include <deque>
// Non-owning view of a string.
class __unsafe SRef {
  const std::string* p_;
public:
  __unsafe explicit SRef(const std::string& s [[clang::lifetimebound]]) : p_(&s) {}
  SRef(const SRef&) = default;
  SRef& operator=(const SRef&) = default;
  __unsafe const std::string& get() const [[clang::lifetimebound]] { return *p_; }
  __unsafe char first() const { return (*p_)[0]; }
};
int main(int argc, char**) { std::deque<SRef> a, b; { std::string s(40, 'a'); (argc ? a : b).emplace_front(s); } return a.empty() ? 0 : a[0].first(); }
