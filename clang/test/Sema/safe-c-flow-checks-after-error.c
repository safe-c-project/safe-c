// One ordinary error in a file must not switch off the flow checks (nullable
// pointers) for every other function: in the SQLite port two such errors hid
// about 2,400 others. A body with no error of its own is still checked, and a
// note counts the bodies that were not.
// RUN: %clang_cc1 -triple arm64-apple-macosx -fsyntax-only -fsafe-c -fbounds-safety \
// RUN:   -fnullability-safety -fnullability-default=nonnull -Werror=nullability-safety \
// RUN:   -include safec.h -verify=expected,broken %s
// RUN: %clang_cc1 -triple arm64-apple-macosx -fsyntax-only -fsafe-c -fbounds-safety \
// RUN:   -fnullability-safety -fnullability-default=nonnull -Werror=nullability-safety \
// RUN:   -include safec.h -verify -DFIXED %s
// The note is not lost to -w.
// RUN: %clang_cc1 -triple arm64-apple-macosx -fsyntax-only -fsafe-c -fbounds-safety \
// RUN:   -fnullability-safety -fnullability-default=nonnull -Werror=nullability-safety \
// RUN:   -include safec.h -w -verify=expected,broken %s

struct T { int x; };
void use(struct T *p);

int before(struct T *_Nullable p) {
  use(p); // expected-error {{passing nullable pointer to nonnull parameter 'p'}} expected-note {{add a null check}}
  return p->x; // expected-error {{dereference of nullable pointer}} expected-note {{add a null check}}
}

#ifndef FIXED
int broken(struct T *_Nullable p) {
  int n = undeclared; // broken-error {{use of undeclared identifier 'undeclared'}}
  return p->x + n; // not checked: this body has an error
}
#endif

int after(struct T *_Nullable p) {
  return p->x; // expected-error {{dereference of nullable pointer}} expected-note {{add a null check}}
}

// broken-note@* {{1 function body with errors was not checked for nullable pointers, locks or lifetimes, and may have more errors}}
