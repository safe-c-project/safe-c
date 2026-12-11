// expect: a [[gsl::Owner]] class with its own destructor or raw pointer storage, and a copy or move the compiler writes
// An owner with raw storage and the compiler's copy constructor: the copy
// shares the pointer, and both destructors free it.
#include <cstdlib>
template <class T> class [[gsl::Owner(T)]] buf {
  T *p_ = nullptr;
public:
  __unsafe buf() { p_ = static_cast<T *>(std::malloc(sizeof(T))); }
  __unsafe ~buf() { std::free(p_); }
};
int f() {
  buf<int> a;
  buf<int> b = a;
  return 0;
}
