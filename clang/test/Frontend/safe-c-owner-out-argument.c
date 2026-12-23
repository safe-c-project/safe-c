// 'f(&x)' may free or replace x's pointer, so a read of x made before the call
// in the same expression ends with it.
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify %s
#include <safec.h>
#include <stdlib.h>
#include <string.h>
static int drop(int *_Owned _Nullable *p) { free(_Take(*p)); return 0; }
static void take(int *_Owned _Nullable a, int b) { free(a); }
static int get(const int *_Nullable a, int b) { return a ? *a + b : b; }

void freed_twice(void) {
  int *_Owned _Nullable __single p = malloc(sizeof(int));
  take(p, drop(&p)); // expected-error {{}} expected-note 0+ {{}}
}
int read_after_free(void) {
  int *_Owned _Nullable __single p = malloc(sizeof(int));
  int r = get(p, drop(&p)); // expected-error {{}} expected-note 0+ {{}}
  free(p);
  return r;
}
int in_a_branch(int c) {
  int *_Owned _Nullable __single p = malloc(sizeof(int));
  int r = get(p, c ? 0 : drop(&p)); // expected-error {{}} expected-note 0+ {{}}
  free(p);
  return r;
}
static void passed_on(int *_Owned _Nullable *pp) {
  (void)get(*pp, drop(pp)); // expected-error {{}} expected-note 0+ {{}}
}
struct H { int *_Owned _Nullable q; };
int a_field(struct H *h) {
  return get(h->q, drop(&h->q)); // expected-error {{}} expected-note 0+ {{}}
}
// Where the two branches of a test meet, p may be null again.
int tested_then_joined(void) {
  int k = 0;
  int *_Owned _Nullable __single p = malloc(sizeof(int));
  if (!p) return 0;
  (void)drop(&p);
  if (p) k++;
  memset(p, 0, sizeof *p); // expected-error {{}} expected-note 0+ {{}}
  free(p);
  return k;
}

// Accepted.
int in_order(void) {
  int *_Owned _Nullable __single p = malloc(sizeof(int));
  int r = get(p, 1);
  drop(&p);
  if (p) r += *p;
  r += get(p, 2);
  free(p);
  return r;
}
int returns_when_null(void) {
  int *_Owned _Nullable __single p = malloc(sizeof(int));
  drop(&p);
  if (!p) return 0;
  memset(p, 0, sizeof *p);
  int r = *p;
  free(p);
  return r;
}
static void on(int *_Owned _Nullable *pp) { (void)drop(pp); }
int through(void) {
  int *_Owned _Nullable __single p = malloc(sizeof(int));
  on(&p);
  int r = p ? *p : 0;
  free(p);
  return r;
}
