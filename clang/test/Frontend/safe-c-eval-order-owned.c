// RUN: %clang -fsafe-c -fsafe-c-bounds=runtime -Xclang -verify -Xclang -verify-ignore-unexpected=note -fsyntax-only %s

// An owner holds a whole block, which a field or a variable is not in. A borrow may point at one.
#include <safec.h>

struct vec { int *_Owned _Nullable __counted_by(cap) d; int len, cap; };

void push(struct vec *v, int x) {
  if (v->d && v->len < v->cap)
    v->d[v->len++] = x;
}
int twice(struct vec *v, int i, int j) {
  return v->d ? v->d[i]++ + v->d[j] : 0; // expected-error {{unsequenced modification and access to 'v->d[i]'}}
}
void borrowed(int *__counted_by(n) d, int n, struct vec *v, int x) {
  d[v->len++] = x; // expected-error {{unsequenced}}
}
