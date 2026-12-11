// A lambda inside a member reads the class's own fields (red team 2 fp1: was refused).
// FP probe: static member and another instance's count, all inside the class
#include <cstddef>
class [[gsl::Owner(int)]] ibuf {
  union { int e_[4]; };
  std::size_t n_ = 0;
public:
  ibuf() {}
  static bool same(const ibuf &a, const ibuf &b) { return a.n_ == b.n_; }
  bool lt(const ibuf &o) const { return n_ < o.n_; }
  std::size_t size() const { return [this] { return n_; }(); }
};
int main() { ibuf a, b; return ibuf::same(a, b) && !a.lt(b) ? 0 : 1; }
