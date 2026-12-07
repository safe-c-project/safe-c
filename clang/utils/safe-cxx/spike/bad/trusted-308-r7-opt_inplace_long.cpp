// expect: local variable 'l' does not live long enough
// Round 7: the library converts the argument to a temporary for a constructor reference parameter; the element keeps a temporary that dies with the call.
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
int main() { long l = 7; std::optional<Watch> o(std::in_place, l); return o ? o->get() : 0; }
