// expect: a structured binding of a [[gsl::Owner]] class
// Red team a16: A structured binding reaches an owner's storage.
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
  auto &[pa] = a;
  auto &[pb] = b;
  pb = pa;
  return 0;
}
