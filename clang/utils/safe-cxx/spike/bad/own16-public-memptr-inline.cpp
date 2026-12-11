// expect: a pointer to a member of a [[gsl::Owner]] class
// Red team a17b: obj.*&C::field writes an owner's storage without a member expression.
#include <cstdlib>
template <class T> struct [[gsl::Owner(T)]] pbox {
  T *p_ = nullptr;
  pbox() = default;
  pbox(const pbox &) = delete;
  pbox &operator=(const pbox &) = delete;
  __unsafe ~pbox() { std::free(p_); }
  __unsafe void make() { if (!p_) p_ = static_cast<T *>(std::calloc(1, sizeof(T))); }
};
int main() {
  pbox<int> a, b;
  a.make();
  b.*(&pbox<int>::p_) = a.*(&pbox<int>::p_);
  return 0;
}
