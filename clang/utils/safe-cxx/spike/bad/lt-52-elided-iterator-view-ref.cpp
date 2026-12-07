// expect: handing out the view object a reference parameter refers to, rather than what that view borrows
// Elision picks the iterator parameter; the body returns an iterator a view-class reference parameter holds.
#include <string>
#include <string_view>
#include <vector>
class [[gsl::Pointer]] Src {
  std::string_view s_;
public:
  explicit Src(std::string_view s) : s_(s) {}
  std::string_view get() const { return s_; }
};
class [[gsl::Pointer]] Rows {
  std::vector<int>::const_iterator b_;
public:
  explicit Rows(std::vector<int>::const_iterator b) : b_(b) {}
  std::vector<int>::const_iterator first() const { return b_; }
};
static std::vector<int>::const_iterator pick(std::vector<int>::const_iterator a, const Rows &r) {
  return r.first();
}
int main() {
  std::vector<int> keep(1, 1);
  std::vector<int> v(64, 9);
  auto it = pick(keep.begin(), Rows(v.begin()));
  v = std::vector<int>(4096, 1);
  return *it;
}
