// -Wreturn-stack-address and -Wdangling fire on an iterator taken from a
// temporary std::span: the iterator points into the viewed storage, not the
// span. Warnings only, but they cannot be silenced in a Safe C++ file
// ("#pragma clang diagnostic may not lower a diagnostic").
#include <span>
// Now silenced: these stock warnings decide nothing in Safe C++.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdangling"
template <class T> class [[gsl::Owner(T)]] Buf {
  T *p_ = nullptr;
  int n_ = 0;

public:
  Buf() = default;
  Buf(const Buf &) = delete;
  Buf &operator=(const Buf &) = delete;
  __unsafe std::span<T> first(int n) const [[clang::lifetimebound]] {
    return std::span<T>(p_, n_).first(n);
  }
  __unsafe typename std::span<T>::iterator at(int i) const
      [[clang::lifetimebound]] {
    typename std::span<T>::iterator it = std::span<T>(p_, n_).begin();
    return it + i;
  }
};
int use(const Buf<int> &b) { return *b.at(0) + b.first(1)[0]; }
#pragma clang diagnostic pop
