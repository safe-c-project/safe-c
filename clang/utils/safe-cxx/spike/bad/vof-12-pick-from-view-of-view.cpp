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
};
class [[gsl::Pointer]] B {
  S v_;

public:
  B(S v) : v_(v) {}
  S pick(B o) const { return o.v_; }
  char at0() const { return v_.at0(); }
};
int main() {
  std::string keep = LONG;
  B a{S{keep}};
  S r(keep);
  {
    std::string t = LONG;
    r = a.pick(B(S(t)));
  }
  return r.at0();
}
