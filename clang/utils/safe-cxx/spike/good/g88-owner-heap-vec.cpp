// A [[gsl::Owner]] container with raw pointer storage, used from checked code.
#include <cstddef>
#include <cstdlib>
#include <new>
#include <type_traits>
// A container of our own: its storage is a raw pointer that only its
// '__unsafe' methods touch.
template <class T> class [[gsl::Owner(T)]] heap_vec {
  // Reallocation moves elements one by one; a throwing move would leave
  // some moved twice.
  static_assert(std::is_nothrow_move_constructible_v<T>);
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
#include <string>
struct names {
  heap_vec<std::string> all;
};
int sum() {
  heap_vec<int> v;
  v.push_back(1);
  v.push_back(2);
  int s = 0;
  for (std::size_t i = 0; i < v.size(); ++i)
    s += v[i];
  names n;
  n.all.push_back("a");
  return s + int(n.all[0].size());
}
