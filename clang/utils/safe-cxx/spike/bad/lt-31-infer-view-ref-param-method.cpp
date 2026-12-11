// expect: handing out the view object a reference parameter refers to, rather than what that view borrows
// Narrowing: the body returns either a or what view-class parameter b borrows (b taken by reference).
#include <string>
#include <string_view>
class [[gsl::Pointer]] Src {
  std::string_view s_;
public:
  explicit Src(std::string_view s) : s_(s) {}
  std::string_view get() const { return s_; }
};
std::string_view pick(const std::string &a, const Src &b) {
  if (a.empty())
    return b.get();
  return a;
}
int main() {
  std::string none;
  std::string_view r = pick(none, Src(std::string(64, 'q')));
  return (int)(unsigned char)r[0];
}
