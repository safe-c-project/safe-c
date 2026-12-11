// expect: local variable 't' does not live long enough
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
  S(S a, int) : s_(a.s_) {}
};
int main() {
  std::string keep = LONG;
  S out(keep);
  {
    std::string t = LONG;
    out = S(S(t), 0);
  }
  return out.at0();
}
