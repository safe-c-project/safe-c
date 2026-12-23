// A local pointer holds its bounds too, so its size is not an address's.
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety -fnullability-default=nonnull \
// RUN:   -include safec.h -triple aarch64-linux-gnu -verify -verify-ignore-unexpected=note %s
struct node { struct node *_Nullable __unsafe_indexable next; };
unsigned long f(int *param, struct node *n) {
  int x[4] = {0};
  int *p = x; // no error: 'p' is only measured
  int *__single s = &x[0];
  unsigned long bad = sizeof(p); // expected-warning {{'sizeof(p)' is 24 bytes, not the 8 of an address}}
  return bad + sizeof(s) + sizeof(param) + sizeof(n->next) + sizeof(int *) + sizeof(*p) + sizeof(x);
}
