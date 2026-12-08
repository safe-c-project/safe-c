// A library header is vouched for by its author's marks, wherever it is
// found: an __unsafe function or static method, a class __unsafe, a
// [[gsl::Owner]] class and a [[gsl::Pointer]] class may be called from checked
// code whether the header comes in with -I or with -isystem. Under -isystem a
// declaration nobody marked stays refused: being in a system directory is not
// a vouch (issue #112). Reported in issues #138 and #139.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/inc -verify=sys %t/use.cpp
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -I %t/inc -verify=usr %t/use.cpp
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -isystem %t/inc -verify %t/unmarked.cpp

//--- inc/vouched.h
#pragma once
// Stands in for libc++, the only standard library Safe C++ accepts.
#define _LIBCPP_VERSION 1

__unsafe int trusted_fn(int x);

struct Helper {
  __unsafe static int trusted_static(int x);
};

class __unsafe TrustedBox {
  const int *p_ = nullptr;
public:
  explicit TrustedBox(const int &x) { init(x); }
  int first() const { return peek(); }
private:
  __unsafe void init(const int &x) { p_ = &x; }
  __unsafe int peek() const { return p_ ? *p_ : 0; }
};

class [[gsl::Pointer]] IntView {
  const int &r_;
public:
  explicit IntView(const int &r) : r_(r) {}
  int get() const { return r_; }
  bool empty() const { return r_ == 0; }
};

class [[gsl::Owner(int)]] IntBox {
  int n_ = 0;
public:
  int size() const { return n_; }
  IntView view() const { return IntView(n_); }
};

int view_size(IntView v);

namespace lib {
int unmarked_fn(int x);
struct Unmarked {
  int get() const { return 1; }
  static int make() { return 2; }
};
} // namespace lib

//--- use.cpp
// usr-no-diagnostics
// sys-no-diagnostics
#include <vouched.h>

int use(const int &x, const IntBox &b, IntView v) {
  TrustedBox t(x);
  return trusted_fn(1) + Helper::trusted_static(2) + t.first() + b.size() +
         b.view().get() + b.view().empty() + v.get() + view_size(v);
}

//--- inc/rawview.h
#pragma once
class [[gsl::Pointer]] RawView {
  const int *p_;
public:
  explicit RawView(const int &r) : p_(&r) {}
  const int *ptr() const { return p_; }
};

//--- unmarked.cpp
#include <vouched.h>
#include <rawview.h>

// A view, like an owner, may not hand checked code a raw pointer.
int raw(const RawView &v) {
  return *v.ptr(); // expected-error {{a raw pointer from a [[gsl::Pointer]] class's method is not allowed in Safe C++}}
}

int unmarked(const lib::Unmarked &u) {
  return lib::unmarked_fn(1) + // expected-error {{'unmarked_fn' is not allowed in Safe C++; it is not on the Safe C++ library list yet}}
         u.get() +             // expected-error {{'get' is not allowed in Safe C++; it is not on the Safe C++ library list yet}}
         lib::Unmarked::make(); // expected-error {{'make' is not allowed in Safe C++; it is not on the Safe C++ library list yet}}
}
