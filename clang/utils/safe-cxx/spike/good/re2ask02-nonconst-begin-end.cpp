// An owner container of our own with non-const begin()/end(): iterating it
// is refused ("'it' points into 'a', which a later call may move or free"),
// because the loop condition's a.end() is a non-const call. For std
// containers the checker knows end() changes nothing. Workaround used in
// RE2's SparseArray: only const begin()/end() returning a mutable iterator.
#include <cstddef>
#include <span>
template <class T> class [[gsl::Owner(T)]] Arr {
  T *p_ = nullptr;
  int n_ = 0;

public:
  __unsafe explicit Arr(int n) : p_(new T[n]()), n_(n) {}
  Arr(const Arr &) = delete;
  Arr &operator=(const Arr &) = delete;
  __unsafe ~Arr() { delete[] p_; }
  __unsafe typename std::span<T>::iterator begin() [[clang::lifetimebound]] {
    return std::span<T>(p_, n_).begin();
  }
  __unsafe typename std::span<T>::iterator end() [[clang::lifetimebound]] {
    return std::span<T>(p_, n_).end();
  }
};
int sum() {
  Arr<int> a(4);
  int s = 0;
  for (auto it = a.begin(); it != a.end(); ++it)
    s += *it;
  return s;
}
