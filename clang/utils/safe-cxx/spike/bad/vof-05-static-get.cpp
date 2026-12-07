// expect: handing out the view object a reference parameter refers to, rather than what that view borrows
#include <string>
#include <string_view>
#include <vector>
#define LONG "a string long enough to live on the heap, not inline"
#define LONGER LONG LONG LONG
#define VIEW                                                                   \
  std::string_view s_;                                                         \
                                                                               \
public:                                                                        \
  S(const std::string &s) : s_(s) {}                                           \
  char at0() const { return s_[0]; }
class [[gsl::Pointer]] S {
  VIEW
  static std::string_view get(const S &o) { return o.s_; }
};
int main() {
  std::string_view r;
  {
    std::string t = LONG;
    r = S::get(S(t));
  }
  return r[0];
}
