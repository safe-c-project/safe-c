// expect: local variable 'sh' does not live long enough
// Round 8: a conversion temporary made inside a library build, or borrows added through an object expression that is not the variable.
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <optional>
#include <memory>
#include <utility>
// Watches an int by reference.
class __unsafe Watch {
  const int* p_;
public:
  __unsafe explicit Watch(const int& x [[clang::lifetimebound]]) : p_(&x) {}
  Watch(const Watch&) = default;
  Watch& operator=(const Watch&) = default;
  __unsafe int get() const { return *p_; }
};
int main() { short sh = 2; std::vector<Watch> v; v.emplace(v.end(), sh); return v[0].get(); }
