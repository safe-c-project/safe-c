// The address of a '_View' parameter's own field ends with the view, not with
// what the view's pointer borrows.
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify %s
#include <safec.h>
struct _View V { const int *p; int n; int a[2]; };

const int *number(const struct V *v) {
  return &v->n; // expected-error {{}} expected-note 0+ {{}}
}
const int *element(const struct V *v) {
  return &v->a[1]; // expected-error {{}} expected-note 0+ {{}}
}
const int *through(const int *p) { return p; }
const int *passed(const struct V *v) {
  return through(&v->n); // expected-error {{}} expected-note 0+ {{}}
}
void itself(struct V *v) {
  v->p = &v->n;
} // expected-error {{'v' is left with a pointer that is not inside the one it came with}} expected-note 0+ {{}}

// Accepted: what the pointer borrows, and the storage while the call runs.
const int *pointer(const struct V *v) { return v->p; }
int moved(struct V *v) { v->n++; v->p = v->p; return v->n; }
static int read(const int *p) { return *p; }
int used(const struct V *v) { return read(&v->n) + read(&v->a[0]) + *v->p; }
int caller(void) {
  int y = 1;
  const int *r;
  { struct V v = {&y, 5, {0, 0}}; r = pointer(&v); y = used(&v); }
  return *r;
}
