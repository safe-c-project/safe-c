// expect: parameter in intra-TU function should be annotated [[clang::lifetimebound]]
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
  std::string_view pick(S o) const { return o.s_; }
};
int main() {
  std::string keep = LONG;
  S a(keep);
  std::string_view r;
  {
    std::string t = LONG;
    S b(t);
    r = a.pick(b);
  }
  return r[0];
}
