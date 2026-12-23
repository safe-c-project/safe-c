// Facts the prover must drop, or must not take: each function here was once
// accepted and could read out of bounds.
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -triple aarch64-linux-gnu -isystem %S/Inputs -verify %s

typedef __SIZE_TYPE__ size_t;
struct S { int i, j; };
struct In { int i; };
struct O { struct In t; int k; };
struct Bits { int b : 4; unsigned u : 3; };
enum E { A, B };
int rd(const int *__counted_by(n) p, int n, int i, int x) _Pre(i >= 0 && i < n); // expected-note 0+{{}}

// A null pointer's count may be negative.
__bounds_proven int null_count(const int *__counted_by_or_null(n) _Nullable p, int n) {
  int a[10] = {0};
  const int *_Nullable q = p;
  if (n < 10)
    return a[n] + (q == 0); // expected-error {{cannot prove}} expected-note 0+{{}}
  return 0;
}
__bounds_proven int not_null_count(const int *__counted_by(n) p, int n) {
  int a[10] = {0};
  const int *q = p;
  if (n < 10)
    return a[n] + (q == 0);
  return 0;
}

// After 'p++', '*p' is the next element.
__bounds_proven int moved(const int *__counted_by(n) s, int n) {
  int a[10] = {0};
  if (n < 2)
    return 0;
  const int *p = s;
  if (*p >= 0 && *p < 10) {
    p++;
    return a[*p]; // expected-error {{cannot prove}} expected-note 0+{{}}
  }
  return 0;
}
__bounds_proven int walk(const int *__counted_by(n) s, int n) {
  int r = 0;
  const int *p = s;
  for (int i = 0; i < n; i++)
    r += p[i];
  return r;
}

// Storing a struct member replaces its fields.
__bounds_proven int nested(int v) {
  int a[10] = {0};
  struct O s = {{1}, 2};
  struct In x = {v};
  if (s.t.i >= 0 && s.t.i < 10) {
    s.t = x;
    return a[s.t.i]; // expected-error {{cannot prove}} expected-note 0+{{}}
  }
  return 0;
}

// A bit-field keeps only its width: 8 reads back as -8.
__bounds_proven int bits(struct Bits *s, int v) {
  int a[10] = {0};
  if (v < 8 || v > 9)
    return 0;
  s->b = v;
  return a[s->b]; // expected-error {{cannot prove}} expected-note 0+{{}}
}
__bounds_proven int bits_fit(struct Bits *s, int v) {
  int a[10] = {0};
  if (v < 0 || v > 7)
    return 0;
  s->u = v;
  return a[s->u];
}

// Which operand runs first is not fixed, so neither value is known.
__bounds_proven int sibling(struct S *s) {
  int a[10] = {0};
  int k = s->i + (s->i = 0, 0);
  return a[k]; // expected-error {{cannot prove}} expected-note 0+{{}}
}
__bounds_proven int argument(struct S *s) {
  int a[10] = {0};
  return rd(a, 10, s->i, s->i = 2); // expected-error 2{{cannot prove}} expected-note 0+{{}}
}
__bounds_proven int other_field(struct S *s) {
  int a[10] = {0};
  if (s->i < 0 || s->i > 9)
    return 0;
  return a[s->i] + (s->j = 2);
}
__bounds_proven int in_order(void) {
  int a[10] = {0}, i = 0;
  while (i < 10)
    a[i++] = 1;
  return a[(i = 2)];
}

// A huge offset wraps to before the start.
__bounds_proven const int *wraps(const int *__counted_by(n) p, int n, size_t k) {
  const int *__indexable q = p;
  return &q[k]; // expected-error 1+{{cannot prove}} expected-note 0+{{}}
}

// An inner switch no case of which matches goes on to the outer one's next.
__bounds_proven int inner_switch(int v) {
  int a[10] = {0};
  switch (v) {
  case 11:
    switch (v) {
    case 2:
      return 0;
    }
  case 5:
    return a[v]; // expected-error {{cannot prove}} expected-note 0+{{}}
  }
  return 0;
}
// An enum may hold a value with no name.
__bounds_proven int covered(enum E e, int v) {
  int a[10] = {0};
  switch (e) {
  case A:
    v = 0;
    break;
  case B:
    v = 1;
    break;
  }
  return a[v]; // expected-error {{cannot prove}} expected-note 0+{{}}
}
__bounds_proven int cases(int v) {
  int a[10] = {0};
  switch (v) {
  case 3:
  case 5:
    return a[v];
  }
  return 0;
}
// Neither half is true of a NaN.
__bounds_proven int nan_path(double d, int v) {
  int a[10] = {0};
  if (d < 10.0 || d > 5.0)
    return 0;
  return a[v]; // expected-error {{cannot prove}} expected-note 0+{{}}
}
