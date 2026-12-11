// Declaring a large array must not walk its elements (issue 10: this took
// about a minute before the value-terminated init check skipped element
// types that cannot hold a __terminated_by type). The CPU limit turns a
// regression into a failure (SIGXCPU) instead of a slow pass; a fixed
// compiler needs well under a second.
// RUN: ulimit -t 10
// RUN: %clang_cc1 -fsyntax-only -fbounds-safety -verify %s
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify %s

// expected-no-diagnostics

#include <ptrcheck.h>

// Elements that hold a __terminated_by array: past the initializers every
// element is checked the same way, so only the first of them is walked.
struct name { char s[8] __null_terminated; };
static _Thread_local struct name t[0x7fffffff];
static _Thread_local struct name u[0x7fffffff] = {{"a"}, {"b"}};

static _Thread_local char g[0x7fffffff];

int main(void) {
  double a[0x7fffffff];
  struct { int x; char s[16]; } b[0x7fffff];
  (void)a; (void)b; (void)g; (void)t; (void)u;
  return 0;
}
