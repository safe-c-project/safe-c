// RUN: %clang_cc1 -fsyntax-only -fbounds-safety -verify %s

// Each of these crashed the compiler instead of giving an error.

#include <ptrcheck.h>

int *_Nullable make(void);
void atomic_local(void) {
  _Atomic(int *_Nullable) a = make(); // expected-error {{_Atomic on '__bidi_indexable' pointer is not yet supported}}
  _Atomic(int *_Nonnull) b = make();  // expected-error {{_Atomic on '__bidi_indexable' pointer is not yet supported}}
  _Atomic(int *_Nullable) c;          // expected-error {{_Atomic on '__bidi_indexable' pointer is not yet supported}}
  _Atomic(int *) d = make();          // expected-error {{_Atomic on '__bidi_indexable' pointer is not yet supported}}
  _Atomic(int *__single _Nullable) ok = make();
}

void nontemporal(int *__single q) {
  int *p = q;
  int *__single s = q;
  __builtin_nontemporal_store(p, &p);     // expected-error {{a pointer with bounds is more than one word, so it cannot be written in one nontemporal access}}
  (void)__builtin_nontemporal_load(&p);   // expected-error {{a pointer with bounds is more than one word, so it cannot be read in one nontemporal access}}
  __builtin_nontemporal_store(q, &s);
  (void)__builtin_nontemporal_load(&s);
}

int rows(int n, int p[n][n]);
int bytes(int n, int (*__sized_by(n) p)[4]);
int fixed(int n, int p[n][4]);
int call(void) {
  int c[4][4] = {0};
  return rows(4, c) + // expected-error {{cannot check the bounds of the argument for 'p': its row length is another parameter; pass a flat array and its size}}
         bytes(64, c) + fixed(4, c);
}
