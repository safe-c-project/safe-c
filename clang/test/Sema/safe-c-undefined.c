// RUN: %clang_cc1 -fsafe-c -fbounds-safety -fsyntax-only -verify %s

// Undefined behavior (C23 J.2) with no check of its own elsewhere.

int cast(volatile int *v) { return *(int *)v; } // expected-error {{removes 'volatile'}}
int castKept(volatile int *v) { return *(volatile int *)v; }

int local(int *p) {
  int *restrict q = p; // expected-error {{'restrict' promises}}
  return *q;
}

long arrays(void) {
  int a[4] = {0}, b[4] = {0};
  if (a < b) // expected-error {{two arrays}} expected-warning {{always evaluates to a constant}}
    return &a[1] - &b[0]; // expected-error {{'a' and 'b' are two arrays}}
  return &a[1] - &a[0];
}
int equal(void) {
  int a[4] = {0}, b[4] = {0};
  return &a[0] == &b[0];
}
