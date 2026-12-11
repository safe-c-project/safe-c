// Storing a call result into a pointer to a struct with a counted flexible
// array: bounds safety computes the upper bound as p->a + p->n on the call
// result, which is evaluated once, so nothing there is unordered.
// RUN: %clang_cc1 -mllvm -safe-c-redeclared=false -fsyntax-only -fsafe-c -fbounds-safety -include safec.h -verify %s

struct L { int n; int a[] __counted_by(n); };
struct H { struct L *_Unchecked pL; struct H *_Unchecked next; };
struct L *dup(struct L *p);

void store_call(struct H *h, struct H *g) {
  h->pL = dup(g->pL);
}

// expected-no-diagnostics
