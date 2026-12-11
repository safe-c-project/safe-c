// expect: a [[gsl::Owner]] class with its own destructor or raw pointer storage, and a copy or move the compiler writes
// Red team a05: A copy defaulted outside the class copies the raw storage pointer.
#include <cstddef>
#include <cstdlib>
#include <new>
// A container of our own: its storage is a raw pointer that only its
// '__unsafe' methods touch.
template <class T> class [[gsl::Owner(T)]] heap_vec {
  T *p_ = nullptr;
  std::size_t n_ = 0;
  std::size_t cap_ = 0;
public:
  heap_vec() = default;
  heap_vec(const heap_vec &) = delete;
  heap_vec &operator=(const heap_vec &) = delete;
  __unsafe ~heap_vec() {
    while (n_)
      p_[--n_].~T();
    std::free(p_);
  }
  __unsafe void push_back(const T &x) {
    if (n_ == cap_) {
      std::size_t c = cap_ ? cap_ * 2 : 4;
      T *q = static_cast<T *>(std::malloc(c * sizeof(T)));
      if (!q)
        __builtin_trap();
      for (std::size_t i = 0; i < n_; ++i) {
        new (q + i) T(static_cast<T &&>(p_[i]));
        p_[i].~T();
      }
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
  __unsafe std::size_t size() const { return n_; }
};
template <class T> class [[gsl::Owner(T)]] hv2 {
  T *p_ = nullptr;
public:
  hv2() = default;
  hv2(const hv2 &);
  __unsafe ~hv2() { std::free(p_); }
  __unsafe void make(T x) { if (!p_) { p_ = static_cast<T *>(std::malloc(sizeof(T))); if (!p_) __builtin_trap(); } new (p_) T(x); }
};
template <class T> hv2<T>::hv2(const hv2 &) = default;
class [[gsl::Owner(int)]] ibox {
  int *p_ = nullptr;
public:
  ibox() = default;
  ibox(const ibox &);
  ibox &operator=(const ibox &) = delete;
  __unsafe ~ibox() { std::free(p_); }
  __unsafe void make(int x) { if (!p_) { p_ = static_cast<int *>(std::malloc(sizeof(int))); if (!p_) __builtin_trap(); } *p_ = x; }
};
ibox::ibox(const ibox &) = default;
int main() {
  ibox a;
  a.make(1);
  ibox b = a;
  return 0;
}
