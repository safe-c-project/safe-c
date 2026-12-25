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
  S(S a, int) : s_(a.s_) {}
  S rebuild(S o) const { return S(o, 0); }
};
int main() {
  std::string keep = LONG;
  S a(keep);
  S out(keep);
  {
    std::string t = LONG;
    out = a.rebuild(S(t));
  }
  return out.at0();
}
