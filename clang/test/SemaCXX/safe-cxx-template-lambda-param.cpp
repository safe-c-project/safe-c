// A lambda that captures by reference may be passed to a function template
// whose instantiated body only calls the parameter, or passes it on to a call
// where the same holds (or to a standard algorithm that calls it before it
// returns). Such a call runs the lambda only before it returns, as an
// algorithm does, so its captures are checked as the algorithm's are: each
// one it changes is a mutable argument of the call. A template that keeps the
// parameter anywhere, or one whose definition is not visible, still refuses
// the lambda.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/sys -verify -verify-ignore-unexpected=note %t/use.cpp

//--- sys/std
#define _LIBCPP_VERSION 210000
namespace std {
inline namespace __1 {
template <class T> struct [[gsl::Owner]] vector {
  vector();
  ~vector();
  T &operator[](unsigned long i);
  T *begin();
  T *end();
  void push_back(const T &);
};
template <class R, class F> void for_each(R &&r, F f);
} // namespace __1
} // namespace std

//--- use.cpp
#include <std>

struct Node {
  std::vector<Node> children;
  int value = 0;
};

template <class F> void each(std::vector<Node> &v, F f) {
  for (auto &n : v)
    f(n);
}
template <class F> void eachConst(std::vector<Node> &v, const F &f) {
  for (auto &n : v)
    f(n);
}
template <class F> void passOn(std::vector<Node> &v, F f) { each(v, f); }
template <class F> void toAlgorithm(std::vector<Node> &v, F f) {
  std::for_each(v, f);
}

void sum(std::vector<Node> &v) {
  int s = 0;
  each(v, [&s](Node &a) { s += a.value; });
  eachConst(v, [&s](Node &a) { s += a.value; });
  passOn(v, [&s](Node &a) { s += a.value; });
  toAlgorithm(v, [&s](Node &a) { s += a.value; });
}

void otherContainer(std::vector<Node> &v) {
  std::vector<Node> w;
  each(v, [&w](Node &a) { w.push_back(a); });
}

// The lambda grows the vector the call iterates.
void growsRange(std::vector<Node> &v) {
  each(v, [&v](Node &a) { v.push_back(a); }); // expected-error {{an argument that overlaps a mutable reference argument is not allowed in Safe C++}}
}

// Templates whose bodies Safe C++ does not check (__unsafe), so only the
// caller's check stands between them and a dangling capture.
template <class F> struct __unsafe Holder {
  F f;
};
// expected-error@+1 2 {{an __unsafe function that returns a reference, pointer or view without saying what it borrows from is not allowed in Safe C++}}
template <class F> __unsafe Holder<F> keep(F f) { return Holder<F>{f}; }
// expected-error@+1 {{returning a class that holds a reference, pointer, view or iterator is not allowed in Safe C++}}
template <class V, class F> __unsafe F give(V &, F f) { return f; }
template <class F> __unsafe void stash(F f) {
  static F saved = f;
  saved(0);
}
// expected-error@+1 {{returning a class that holds a reference, pointer, view or iterator is not allowed in Safe C++}}
template <class F> __unsafe auto wrap(F f) {
  return [f](int x) { f(x); };
}
template <class V, class F> __unsafe void member(V &v, F f) {
  Holder<F> h{f};
  h.f(v[0]);
}
template <class F> __unsafe void toHeap(F f) { (void)new Holder<F>{f}; }
template <class F> __unsafe void passToKeep(F f) { (void)keep(f); }
template <class F> __unsafe void later(F f);

// Kept in a member, returned, kept in a static or a global, captured by a
// lambda that is returned, or handed to a template that keeps it: the lambda
// may outlive the call.
void escapes(std::vector<Node> &v) {
  int s = 0;
  (void)keep([&s](int x) { s += x; });            // expected-error {{a lambda that borrows and may outlive the call is not allowed in Safe C++}}
  (void)give(v, [&s](Node &a) { s += a.value; }); // expected-error {{a lambda that borrows and may outlive the call is not allowed in Safe C++}}
  stash([&s](int x) { s += x; });                 // expected-error {{a lambda that borrows and may outlive the call is not allowed in Safe C++}}
  (void)wrap([&s](int x) { s += x; });            // expected-error {{a lambda that borrows and may outlive the call is not allowed in Safe C++}}
  member(v, [&s](Node &a) { s += a.value; });     // expected-error {{a lambda that borrows and may outlive the call is not allowed in Safe C++}}
  toHeap([&s](int x) { s += x; });                // expected-error {{a lambda that borrows and may outlive the call is not allowed in Safe C++}}
  passToKeep([&s](int x) { s += x; });            // expected-error {{a lambda that borrows and may outlive the call is not allowed in Safe C++}}
  later([&s](int x) { s += x; });                 // expected-error {{a lambda that borrows and may outlive the call is not allowed in Safe C++}}
}
