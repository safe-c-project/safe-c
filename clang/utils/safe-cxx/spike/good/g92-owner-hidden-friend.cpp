// A hidden friend defined in an owner class reads its fields (red team 2 a11: was refused).
// hidden friend written by the class (swap-like) touching the count
#include <cstddef>
class [[gsl::Owner(int)]] ibuf {
  union { int e_[4]; };
  std::size_t n_ = 0;
public:
  ibuf() {}
  friend void reset(ibuf &b) { b.n_ = 0; }
};
int main() { ibuf b; reset(b); return 0; }
