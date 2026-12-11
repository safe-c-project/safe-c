// expect: a pointer to a member of a [[gsl::Owner]] class
// Red team 2 a28: A private __unsafe method reached by a member pointer template argument, called in an injected friend.
// robbed private member fn pointer called inside a friend injected by the explicit instantiation
#include <cstddef>
class [[gsl::Owner(int)]] ibuf {
  union { int e_[4]; };
  std::size_t n_ = 0;
  __unsafe void set_len(std::size_t k) { n_ = k; }
public:
  ibuf() {}
  __unsafe int &operator[](std::size_t i) [[clang::lifetimebound]] { if (i >= n_) __builtin_trap(); return e_[i]; }
};
struct tag { friend void poke(tag, ibuf &); };
template <void (ibuf::*P)(std::size_t)> struct rob { friend void poke(tag, ibuf &b) { (b.*P)(8); } };
template struct rob<&ibuf::set_len>;
int main() { ibuf b; poke(tag{}, b); return b[7]; }
