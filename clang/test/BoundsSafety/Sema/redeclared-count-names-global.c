// RUN: %clang_cc1 -fsyntax-only -fbounds-safety -verify %s

// The code that suggests a fix took every name in a count for a parameter.

#include <ptrcheck.h>

extern const int kCount;
void f(const int *p); // expected-note {{previous declaration is here}}
void f(const int *__counted_by(kCount) p); // expected-error {{conflicting '__counted_by' attribute with the previous function declaration}}
void g(const int *p, int n); // expected-note {{previous declaration is here}}
void g(const int *__counted_by(kCount + n) p, int n); // expected-error {{conflicting '__counted_by' attribute with the previous function declaration}}
