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
  char late() const {
    std::string_view v = s_;
    {
      std::string t = LONG;
      S o(t);
      v = o.s_;
    }
    return v[0];
  }
};
int main() {
  std::string keep = LONG;
  S a(keep);
  return a.late();
}
