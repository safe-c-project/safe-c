// expect: stack memory associated with local variable 's' is returned
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
class [[gsl::Pointer]] V {
  std::string_view s_;

public:
  V(std::string_view s) : s_(s) {}
  char at(std::size_t i) const { return s_[i]; }
  std::size_t size() const { return s_.size(); }
  std::string_view str() const { return s_; }
};
class [[gsl::Pointer]] B {
  V v_;
  std::size_t n_ = 0;

public:
  B(V v) : v_(v) {}
  V inner() const { return v_; }
  char first() const { return v_.at(0); }
  std::string_view str() const { return v_.str(); }
  bool same(const B &o) const { return o.inner().size() == v_.size(); }
};
class [[gsl::Pointer]] C {
  B b_;

public:
  C(B b) : b_(b) {}
  char first() const { return b_.first(); }
};
#define LONG "a string long enough to live on the heap, not inline"
class [[gsl::Pointer]] R {
  const std::string &s_;

public:
  R(const std::string &s) : s_(s) {}
  char first() const { return s_[0]; }
};
class [[gsl::Pointer]] BR {
  R r_;

public:
  BR(R r) : r_(r) {}
  char first() const { return r_.first(); }
};
BR make() {
  std::string s = LONG;
  return BR(R(s));
}
int main() { return make().first(); }
