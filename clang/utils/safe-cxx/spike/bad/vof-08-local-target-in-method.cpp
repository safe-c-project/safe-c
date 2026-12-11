// expect: stack memory associated with local variable 't' is returned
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
  std::string_view fresh() const {
    std::string t = LONG;
    S o(t);
    return o.s_;
  }
};
int main() {
  std::string keep = LONG;
  S a(keep);
  return a.fresh()[0];
}
