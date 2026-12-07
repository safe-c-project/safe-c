// expect: 'a' points into 'v', which a later call may move or free before 'a' is used
// A checked accessor that returns a borrow of the object but grows it first:
// it is not taken as an element accessor, so the reference kept across a
// second call is refused.
#include <cstddef>
#include <cstdlib>
#include <new>
template <class T> class [[gsl::Owner(T)]] heap_vec {
  T *p_ = nullptr;
  std::size_t n_ = 0;
  std::size_t cap_ = 0;
public:
  heap_vec() = default;
  heap_vec(const heap_vec &) = delete;
  heap_vec &operator=(const heap_vec &) = delete;
  __unsafe ~heap_vec() { std::free(p_); }
  __unsafe void push_back(const T &x) {
    if (n_ == cap_) {
      std::size_t c = cap_ ? cap_ * 2 : 4;
      T *q = static_cast<T *>(std::malloc(c * sizeof(T)));
      if (!q)
        __builtin_trap();
      for (std::size_t i = 0; i < n_; ++i)
        new (q + i) T(p_[i]);
      std::free(p_);
      p_ = q;
      cap_ = c;
    }
    new (p_ + n_) T(x);
    ++n_;
  }
  __unsafe T &operator[](std::size_t i) [[clang::lifetimebound]] {
    if (i >= n_)
      __builtin_trap();
    return p_[i];
  }
  // Checked, and it grows the vector before handing out the new element.
  T &append(const T &x) [[clang::lifetimebound]] {
    push_back(x);
    return (*this)[size() - 1];
  }
  std::size_t size() const { return n_; }
};
int f() {
  heap_vec<int> v;
  int &a = v.append(1);
  v.append(2);
  return a;
}
