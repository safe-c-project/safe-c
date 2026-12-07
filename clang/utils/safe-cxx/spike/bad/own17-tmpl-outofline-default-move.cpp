// expect: a [[gsl::Owner]] class with its own destructor or raw pointer storage, and a copy or move the compiler writes
// Red team a22: A template move defaulted outside the class copies the raw storage pointer.
#include <cstdlib>
template <class T> class [[gsl::Owner(T)]] box {
  T *p_ = nullptr;
public:
  box() = default;
  box(const box &) = delete;
  box(box &&);
  box &operator=(const box &) = delete;
  __unsafe ~box() { std::free(p_); }
  __unsafe void make() { if (!p_) p_ = static_cast<T *>(std::calloc(1, sizeof(T))); }
};
template <class T> box<T>::box(box &&) = default;
int main() { box<int> a; a.make(); box<int> b(static_cast<box<int> &&>(a)); return 0; }
