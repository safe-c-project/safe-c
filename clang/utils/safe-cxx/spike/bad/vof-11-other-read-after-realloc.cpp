// expect: 'v' points into 't', which a later call may move or free before 'v' is used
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
  char after(std::string &t) const {
    S o(t);
    std::string_view v = o.s_;
    t = LONGER;
    return v[0];
  }
};
int main() {
  std::string keep = LONG;
  std::string t = LONG;
  S a(keep);
  return a.after(t);
}
