// RUN: %clang_cc1 -fsyntax-only -fbounds-safety -verify -verify-ignore-unexpected=note %s

// Arithmetic on a function name used to assert while looking for a pointer
// declaration to suggest '__counted_by' on.

double cos(double);

void f(int o) {
  const float *p = cos + o - 7; // expected-error{{pointer arithmetic on single pointer 'cos' is out of bounds}}
}
