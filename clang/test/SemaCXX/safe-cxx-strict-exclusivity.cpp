// -fsafe-cxx-strict-exclusivity (measurement only): Rust's exclusivity rule in
// place of invalidation. While a mutable borrow is used later, any other
// access to what it borrows ends it; while a const borrow is used later, any
// non-const access ends it. Without the flag only an operation that may free
// or move the memory does.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/sys -verify=base %t/use.cpp
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -fsafe-cxx-strict-exclusivity -isystem %t/sys -verify=strict,base %t/use.cpp

//--- sys/vector
#pragma clang system_header
#define _LIBCPP_VERSION 210000
namespace std {
inline namespace __1 {
using size_t = decltype(sizeof(0));
template <class T> struct [[gsl::Owner]] vector {
  vector();
  ~vector();
  T &operator[](size_t);
  const T &operator[](size_t) const;
  size_t size() const;
  void push_back(const T &);
};
} // namespace __1
} // namespace std

//--- use.cpp
#include <vector>

// v[1] = 7 is a mutable access to v while r is live; v.size() would be too.
std::size_t mutableBorrowThenRead(std::vector<int> &v) { // #mbr
  int &r = v[0];
  v[1] = 7; // strict-note {{this call may move or free what 'v' holds}}
  std::size_t n = v.size();
  r = 5; // strict-error@#mbr {{'r' points into 'v'}} strict-note {{'r' is used here}}
  return n;
}

int constBorrowThenWrite(std::vector<int> &v) { // #cbw
  const int &c = v[0];
  v[1] = 7; // strict-note {{this call may move or free what 'v' holds}}
  return c; // strict-error@#cbw {{'c' points into 'v'}} strict-note {{'c' is used here}}
}

// Both rules: push_back may move the elements.
int pushBack(std::vector<int> &v) { // base-error {{'r' points into 'v'}}
  int &r = v[0];
  v.push_back(1); // base-note {{this call may move or free what 'v' holds}}
  return r; // base-note {{'r' is used here}}
}

std::size_t borrowNotUsedAfter(std::vector<int> &v) {
  int &r = v[0];
  r = 5;
  v[1] = 7;
  return v.size();
}

int constBorrowThenRead(const std::vector<int> &v) {
  const int &c = v[0];
  std::size_t n = v.size();
  return c + (int)n;
}

// Fields reached through a borrow are accesses through that borrow.
struct S {
  int a{};
  int b{};
};
void throughTheBorrow(std::vector<S> &v) {
  S &e = v[0];
  e.a = 1;
  e.b = e.a;
}
