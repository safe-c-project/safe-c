// A container of our own whose begin() and end() have no const twins and
// return std::span iterators, as RE2's SparseArray did. Safe C++ trusts it as
// a system header.
#pragma once
#include <span>
#include <stdlib.h>
#include <string.h>
template <class T> class [[gsl::Owner]] ownspanvec {
  T *p_ = nullptr;
  unsigned n_ = 0;

public:
  ownspanvec() {}
  explicit ownspanvec(unsigned n)
      : p_((T *)calloc(n ? n : 1, sizeof(T))), n_(n) {}
  ownspanvec(const ownspanvec &) = delete;
  ownspanvec &operator=(const ownspanvec &) = delete;
  ownspanvec(ownspanvec &&o) : p_(o.p_), n_(o.n_) {
    o.p_ = nullptr;
    o.n_ = 0;
  }
  ~ownspanvec() { free(p_); }
  void push_back(const T &x) {
    T *q = (T *)calloc(n_ + 1, sizeof(T));
    if (n_)
      memcpy(q, p_, n_ * sizeof(T));
    q[n_++] = x;
    free(p_);
    p_ = q;
  }
  void clear() {
    free(p_);
    p_ = nullptr;
    n_ = 0;
  }
  unsigned size() const { return n_; }
  typename std::span<T>::iterator begin() {
    return std::span<T>(p_, n_).begin();
  }
  typename std::span<T>::iterator end() { return std::span<T>(p_, n_).end(); }
  T &operator[](unsigned i) {
    if (i >= n_)
      __builtin_trap();
    return p_[i];
  }
  const T &operator[](unsigned i) const {
    if (i >= n_)
      __builtin_trap();
    return p_[i];
  }
};
