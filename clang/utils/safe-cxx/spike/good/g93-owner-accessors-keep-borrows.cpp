// An '__unsafe' accessor of a [[gsl::Owner]] class that returns a borrow of
// the object and has a const twin (operator[] and operator[] const) does not
// end other borrows into it, as std::vector's operator[] doesn't.
#include <cstddef>
#include <new>
template <class T, std::size_t N> class [[gsl::Owner(T)]] fixed_vec {
  union {
    T e_[N];
  };
  std::size_t n_ = 0;
public:
  fixed_vec() {}
  fixed_vec(const fixed_vec &) = delete;
  fixed_vec &operator=(const fixed_vec &) = delete;
  __unsafe ~fixed_vec() {
    while (n_)
      e_[--n_].~T();
  }
  __unsafe void push_back(const T &x) {
    if (n_ == N)
      __builtin_trap();
    new (&e_[n_]) T(x);
    ++n_;
  }
  __unsafe T &operator[](std::size_t i) [[clang::lifetimebound]] {
    if (i >= n_)
      __builtin_trap();
    return e_[i];
  }
  __unsafe const T &operator[](std::size_t i) const [[clang::lifetimebound]] {
    if (i >= n_)
      __builtin_trap();
    return e_[i];
  }
  std::size_t size() const { return n_; }
};
int f() {
  fixed_vec<int, 4> v;
  v.push_back(1);
  v.push_back(2);
  int &a = v[0];
  int &b = v[1];
  return a + b;
}
