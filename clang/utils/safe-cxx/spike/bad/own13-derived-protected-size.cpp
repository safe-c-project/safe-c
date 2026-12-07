// expect: a field of a [[gsl::Owner]] class reached from outside the class
// Red team a08: A derived class writes an owner's protected count.
#include <cstddef>
#include <new>
template <class T, std::size_t N> class [[gsl::Owner(T)]] pvec {
protected:
  union { T e_[N]; };
  std::size_t n_ = 0;
public:
  pvec() {}
  pvec(const pvec &) = delete;
  pvec &operator=(const pvec &) = delete;
  __unsafe ~pvec() { while (n_) e_[--n_].~T(); }
  __unsafe void push_back(const T &x) { if (n_ == N) __builtin_trap(); new (&e_[n_]) T(x); ++n_; }
  __unsafe T &operator[](std::size_t i) [[clang::lifetimebound]] { if (i >= n_) __builtin_trap(); return e_[i]; }
};
struct evil : pvec<int, 4> {
  void grow() { n_ = 100; }
};
int main() {
  evil v;
  v.push_back(1);
  v.grow();
  v[6] = 7; return 0;
}
