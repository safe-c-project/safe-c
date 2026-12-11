// A call argument that already has an error must stay in its slot, as a
// value: constant evaluation run by warnings on the enclosing expression used
// to hit an assertion on it (seen in the Linux kernel's FIELD_GET).
// RUN: %clang_cc1 -fbounds-safety -Weverything -Wno-unused-variable -verify %s

struct S { int a; unsigned m; };

unsigned shift(void *h) {
  struct S *c = (struct S *)(h - 0); // expected-error{{pointer arithmetic on single pointer 'h' is out of bounds}} expected-error{{casts away '__unsafe_indexable'}}
  unsigned long k = __builtin_ctzl(c->m);
  return 1u >> __builtin_ctzl(c->m);
}
// Other -Weverything warnings here are not the point of this test.
// expected-warning-re@* 0+ {{{{.*}}}}
// expected-note-re@* 0+ {{{{.*}}}}
