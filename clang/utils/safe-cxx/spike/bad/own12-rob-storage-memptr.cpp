// expect: a pointer to a member of a [[gsl::Owner]] class
// Red team a07: A member pointer to an owner's storage, reached through the explicit-instantiation access trick.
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
using V = heap_vec<int>;
using MP = int *V::*;
struct tag {};
template <MP M> struct rob { friend void alias(V &a, V &b, tag) { b.*M = a.*M; } };
template struct rob<&V::p_>;
void alias(V &a, V &b, tag);
int main() {
  V a, b;
  a.push_back(1);
  b.push_back(2);
  alias(a, b, tag{});
  return 0;
}
