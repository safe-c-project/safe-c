// RUN: %clang_cc1 -fsafe-c -fbounds-safety -fsyntax-only -verify %s
// A rejected subscript on an unannotated pointer stays in the AST, so the
// return around it is not dropped and no "does not return a value" error
// follows. An earlier non-safety error used to hide this, because the note
// below was counted as an error too.
void u(void) __attribute__((unavailable("x"))); // expected-note {{marked unavailable here}}
void call(void) { u(); } // expected-error {{'u' is unavailable: x}}
int at(int *p, int i) {
  return p[i]; // expected-error {{must use a constant index of 0}} expected-note {{points to exactly one element}}
}
int alone(int *q, int i) {
  return q[i]; // expected-error {{must use a constant index of 0}} expected-note {{points to exactly one element}}
}
// The file has ordinary errors, so the flow checks skip the bodies that hold them and say so.
// expected-note@* {{1 function body with errors was not checked for nullable pointers, locks or lifetimes}}
