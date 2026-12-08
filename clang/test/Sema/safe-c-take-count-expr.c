// _Take of a counted field carries the bounds out with the pointer, so it needs
// a count it can read: one sibling field or a constant.
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -include safec.h -verify %s
struct two { char *_Nullable _Owned __counted_by(n * 2) p; int n; };
struct one { char *_Nullable _Owned __counted_by(n) p; int n; };
char *_Nullable _Owned f(struct two *t) {
  return _Take(t->p); // expected-error {{'_Take' of this field would lose its bounds}}
  // expected-note@* {{2 function bodies with errors were not checked}}
}
char *_Nullable _Owned g(struct one *o) { return _Take(o->p); }
// Through *(&s.p) the count still names the field n, but there is no member
// access to read it from: refused here instead of crashing codegen (#148).
struct or_null { int n; char *_Owned _Nullable __counted_by_or_null(n) p; };
char *_Nullable _Owned h(struct or_null *s) {
  return _Take(*(&s->p)); // expected-error {{'_Take' of this field would lose its bounds}}
}
char *_Nullable _Owned k(struct or_null *s) { return _Take(s->p); }
