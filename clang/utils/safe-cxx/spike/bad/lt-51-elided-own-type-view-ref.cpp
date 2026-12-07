// expect: handing out the view object a reference parameter refers to, rather than what that view borrows
// Elision picks the parameter of the result's own type (a); the body returns what view-class reference b borrows.
#include <string>
#include <string_view>
#include <vector>
class [[gsl::Pointer]] Src {
  std::string_view s_;
public:
  explicit Src(std::string_view s) : s_(s) {}
  std::string_view get() const { return s_; }
};
std::string_view pick(std::string_view a, const Src &b) { return b.get(); }
int main() {
  std::string keep = "k";
  std::string_view r = pick(keep, Src(std::string(64, 'q')));
  return (int)(unsigned char)r[0];
}
