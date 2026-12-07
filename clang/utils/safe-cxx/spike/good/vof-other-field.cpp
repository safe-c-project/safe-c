// A view class reads the fields of another object of its class; the read carries that object's borrows.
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
  bool same(const S &o) const { return o.s_ == s_; }
  bool startsWith(S o) const { return s_.substr(0, o.s_.size()) == o.s_; }
};
int main() {
  std::string t = LONG, u = LONG;
  S a(t);
  S b(S(u), 0);
  return a.same(b) && a.startsWith(b) ? 0 : 1;
}
