// _Take of a counted field carries the bounds out with the pointer, so it needs
// a count it can read: one sibling field or a constant.
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -include safec.h -verify %s
struct two { char *_Nullable _Owned __counted_by(n * 2) p; int n; };
struct one { char *_Nullable _Owned __counted_by(n) p; int n; };
char *_Nullable _Owned f(struct two *t) {
  return _Take(t->p); // expected-error {{'_Take' of this field would lose its bounds}}
  // expected-note@* {{1 function body with errors was not checked}}
}
char *_Nullable _Owned g(struct one *o) { return _Take(o->p); }
