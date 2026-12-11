// A non-template owner with an anonymous storage union (red team a34: was refused).
#include <cstddef>
class [[gsl::Owner(int)]] ibuf {
  union { int e_[4]; };
  std::size_t n_ = 0;
public:
  ibuf() {}
  __unsafe void push(int x) { if (n_ == 4) __builtin_trap(); e_[n_++] = x; }
};
int main() { ibuf b; b.push(1); return 0; }
