// safec.h must not turn a promise that Safe C++ checks, or can't check, into nothing.
// RUN: %clang_cc1 -std=c++20 -fsafe-cxx -fsyntax-only -verify %s
#include <safec.h>

// The compiler defines __bounds_proven, and the header leaves it alone.
#define TEXT_(...) #__VA_ARGS__
#define TEXT(...) TEXT_(__VA_ARGS__)
static_assert(sizeof(TEXT(__bounds_proven)) > 1);
static_assert(sizeof(TEXT(__bounds_unproven)) > 1);

int cxx(unsigned i) _Pre(i < 4); // expected-error {{'cxx' has a '_Pre', which Safe C++ doesn't prove}} expected-note 2 {{}}
struct S {
  S(unsigned i) _Pre(i < 4);          // expected-error {{has a '_Pre'}} expected-note 2 {{}}
  int m(unsigned i) const _Pre(i < 4); // expected-error {{has a '_Pre'}} expected-note 2 {{}}
};

extern "C" int from_c(unsigned i) _Pre(i < 4); // a C header may say it
int call(unsigned i) {
  return from_c(i); // expected-error {{'from_c' has a '_Pre', which Safe C++ doesn't prove}} expected-note 2 {{}}
}
__unsafe int trusted(unsigned i) {
  return i < 4 ? from_c(i) : 0;
}
