// expect: an argument that overlaps a mutable reference argument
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
  char overwrite(std::string &t, S o) const {
    std::string_view v = o.s_;
    t = LONGER;
    return v[0];
  }
};
int main() {
  std::string t = LONG;
  S a(t);
  return a.overwrite(t, S(t));
}
