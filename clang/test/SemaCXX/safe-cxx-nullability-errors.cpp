// Under -fsafe-cxx the nullability analysis reports errors that cannot be
// turned back into warnings.

// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -fnullability-safety -Wno-error=nullability-safety -verify %s

void take(int &r);

void deref(int *_Nullable p) {
  take(*p); // expected-error {{dereference of nullable pointer}} expected-note {{add a null check}}
}
