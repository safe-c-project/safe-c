// expect: an aggregate [[gsl::Owner]] class
// Red team a10: Brace initialization sets an aggregate owner's count from outside.
#include <cstddef>
template <class T, std::size_t N> struct [[gsl::Owner(T)]] agg_vec {
  union { T e_[N]; };
  std::size_t n_ = 0;
  __unsafe T &operator[](std::size_t i) [[clang::lifetimebound]] { if (i >= n_) __builtin_trap(); return e_[i]; }
};
int main() {
  agg_vec<int, 4> v{{}, 7};
  v[6] = 1;
  return 0;
}
