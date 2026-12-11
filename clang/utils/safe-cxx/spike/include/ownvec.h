// A container of our own in a system header, for the owner tests in bad/ and
// good/: raw storage, its own destructor, hand-written copy and move, raw
// pointer iterators and no annotations beyond [[gsl::Owner]]. Safe C++ trusts
// its code like the standard library and checks the code that uses it.
#pragma once
#include <stdlib.h>
#include <string.h>
#include <new>
#include <utility>
template <class T> class [[gsl::Owner]] ownvec {
public:
  using iterator = T *;
  using const_iterator = const T *;
  ownvec() {}
  ownvec(const ownvec &o) { reserve(o.n_); for (unsigned i = 0; i < o.n_; ++i) push_back(o.p_[i]); }
  ownvec(ownvec &&o) noexcept : p_(o.p_), n_(o.n_), cap_(o.cap_) { o.p_ = nullptr; o.n_ = o.cap_ = 0; }
  ownvec &operator=(const ownvec &o) { if (this != &o) { clear(); for (unsigned i = 0; i < o.n_; ++i) push_back(o.p_[i]); } return *this; }
  ownvec &operator=(ownvec &&o) noexcept { swap(o); return *this; }
  ~ownvec() { clear(); free(p_); }
  void swap(ownvec &o) noexcept { std::swap(p_, o.p_); std::swap(n_, o.n_); std::swap(cap_, o.cap_); }
  void reserve(unsigned c) {
    if (c <= cap_) return;
    T *q = (T *)malloc(sizeof(T) * c);
    for (unsigned i = 0; i < n_; ++i) { new (q + i) T(std::move(p_[i])); p_[i].~T(); }
    free(p_); p_ = q; cap_ = c;
  }
  void push_back(const T &x) { if (n_ == cap_) reserve(cap_ ? cap_ * 2 : 1); new (p_ + n_) T(x); ++n_; }
  T &emplace_back() { push_back(T()); return p_[n_ - 1]; }
  void pop_back() { if (!n_) abort(); p_[--n_].~T(); }
  void clear() { while (n_) pop_back(); }
  void resize(unsigned n) { while (n_ > n) pop_back(); while (n_ < n) push_back(T()); }
  unsigned size() const { return n_; }
  bool empty() const { return n_ == 0; }
  T &operator[](unsigned i) { if (i >= n_) abort(); return p_[i]; }
  const T &operator[](unsigned i) const { if (i >= n_) abort(); return p_[i]; }
  T &front() { return (*this)[0]; }
  const T &front() const { return (*this)[0]; }
  T &back() { return (*this)[n_ - 1]; }
  T *begin() { return p_; }
  T *end() { return p_ + n_; }
  const T *begin() const { return p_; }
  const T *end() const { return p_ + n_; }
  T *data() { return p_; }
  T *find(const T &x) { for (T *i = begin(); i != end(); ++i) if (*i == x) return i; return end(); }
  T *release() { T *q = p_; p_ = nullptr; n_ = cap_ = 0; return q; }
  T &at_or_push(unsigned i) { if (i >= n_) resize(i + 1); return p_[i]; }
  unsigned index_of(const T &x) const { for (unsigned i = 0; i < n_; ++i) if (p_[i] == x) return i; return n_; }

private:
  T *p_ = nullptr;
  unsigned n_ = 0, cap_ = 0;
};
template <class T> T &ownvec_first(ownvec<T> &v) { return v[0]; }
