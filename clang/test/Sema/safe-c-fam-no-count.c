// An array with no length (a flexible array member or an extern array of
// unknown size, without a count) has no elements under bounds safety, so any
// use of it traps. Under Safe C that is an error, in '__unsafe' too.
// RUN: %clang_cc1 -mllvm -safe-c-redeclared=false -fsyntax-only -fsafe-c -fbounds-safety -include safec.h -verify %s

struct hdr { int n; int data[]; };
struct counted { int n; int d[] __counted_by(n); };
extern int table[];

int index_it(struct hdr *p, int i) {
  return p->data[i]; // expected-error {{this array has no length, so every access to its elements fails at run time}}
}

int extern_table(int i) {
  return table[i]; // expected-error {{this array has no length, so every access to its elements fails at run time}}
}

// expected-note@*:* {{1 function body with errors was not checked}}
// Inside '__unsafe' the access would trap as well. Its address may be taken.
int index_unsafe(struct hdr *p, int i) {
  int v;
  __unsafe { v = p->data[i]; } // expected-warning {{accessing elements of an unannotated incomplete array always fails at runtime}} expected-error {{this access fails at run time, in '__unsafe' too}}
  return v;
}
unsigned long address_unsafe(void) {
  unsigned long v;
  __unsafe { v = (unsigned long)&table[0]; } // expected-warning {{accessing elements of an unannotated incomplete array always fails at runtime}}
  return v;
}

int index_counted(struct counted *p, int i) { return i >= 0 && i < p->n ? p->d[i] : 0; }

// Naming the struct or taking its size uses no element.
unsigned long size_only(void) { return sizeof(struct hdr); }

// A compound assignment to a count crashed the front end (an assertion that
// only '=' sets a count). Now it gets the same error as '='.
void grow(struct counted *p) {
  p->n *= 2; // expected-error {{assignment to 'p->n' requires an immediately preceding assignment to 'p' with a wide pointer}}
}
