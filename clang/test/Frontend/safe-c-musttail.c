// RUN: %clang -fsafe-c -fsyntax-only -ferror-limit=0 -Xclang -verify %s

// A musttail call runs after the caller's variables are gone, so it can't be
// given a pointer to one.
#define TAIL __attribute__((musttail))
struct frame { int n; int total; };
struct _View span { const int *__counted_by(n) p; int n; };
int use(const int *p);
int use_span(struct span s, int k);
int use_indexable(const int *__indexable p);
int take(int *_Owned p);

int local(const int *p) {
  int x = *p;
  TAIL return use(&x); // expected-error {{'x' ends before this 'musttail' call runs}}
}
int through_variable(const int *p) {
  int x = *p;
  const int *q = &x;
  TAIL return use(q); // expected-error {{'x' ends before this 'musttail' call runs}}
}
int element(const int *p) {
  int x[2] = {*p, 2};
  TAIL return use(&x[1]); // expected-error {{'x' ends before this 'musttail' call runs}}
}
int view(struct span s, int k) {
  int a[4] = {1, 2, 3, 4};
  struct span t = {a, 4};
  TAIL return use_span(t, k); // expected-error {{'a' ends before this 'musttail' call runs}}
}
int indexable(const int *__indexable p) {
  int a[3] = {1, 2, 3};
  TAIL return use_indexable(a); // expected-error {{'a' ends before this 'musttail' call runs}}
}

int given(const int *p) { TAIL return use(p); }
int constant(const int *p) {
  static const int x = 3;
  TAIL return use(&x);
}
int used_before(const int *p) {
  int x = *p;
  (void)use(&x);
  TAIL return use(p);
}
int not_tail(const int *p) {
  int x = *p;
  return use(&x);
}
int view_given(struct span s, int k) {
  struct span t = {s.p, s.n};
  TAIL return use_span(t, k - 1);
}
int moved(int *_Owned p) { TAIL return take(p); }
static void finish(struct frame *f) { f->total++; }
void step(struct frame *f) {
  if (f->n == 0) {
    TAIL return finish(f);
  }
  f->n--;
  TAIL return step(f);
}
