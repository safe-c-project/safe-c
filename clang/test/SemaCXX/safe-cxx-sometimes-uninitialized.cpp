// Under -fsafe-cxx, a local read on a path that never wrote it is an error.
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -Wno-sometimes-uninitialized -verify %s
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -D__unsafe= -verify=plain %s
// plain-no-diagnostics

int ifFalse(bool c) {
  int x;    // expected-note {{initialize the variable 'x' to silence this warning}}
  if (c)    // expected-error {{variable 'x' is used uninitialized whenever 'if' condition is false}} expected-note {{remove the 'if' if its condition is always true}}
    x = 1;
  return x; // expected-note {{uninitialized use occurs here}}
}

enum class E { A, B };
int switchCase(E e) {
  int x; // expected-note {{initialize the variable 'x' to silence this warning}}
  switch (e) {
  case E::A:
    x = 1;
    break;
  case E::B: // expected-error {{variable 'x' is used uninitialized whenever switch case is taken}}
    break;
  }
  return x; // expected-note {{uninitialized use occurs here}}
}

__unsafe int vouched(bool c) {
  int x;    // expected-note {{initialize the variable 'x' to silence this warning}}
  if (c)    // expected-warning {{variable 'x' is used uninitialized whenever 'if' condition is false}} expected-note {{remove the 'if' if its condition is always true}}
    x = 1;
  return x; // expected-note {{uninitialized use occurs here}}
}
