// RUN: %clang_cc1 -fsafe-c -fbounds-safety -fsyntax-only -verify %s

// What one side of an expression writes, the other side doesn't touch, whichever name either one uses
// (Lean: SafeC/EvalOrder.lean).

struct P { int a, b; int *_Nullable q; int n; int buf[8]; struct P *_Nullable next; };
int two(int a, int b);

int field(struct P *p) { return p->a++ + p->a; }               // expected-error {{unsequenced modification and access to 'p->a'}}
int alias(struct P *p, struct P *r) { return p->a++ + r->a; }  // expected-error {{unsequenced modification and access to 'p->a'}}
int pointee(int *p, int *q) { return (*p)++ + *q; }            // expected-error {{unsequenced modification and access to '*p'}}
int mixed(struct P *p, int *q) { return p->a++ + *q; }         // expected-error {{unsequenced modification and access to 'p->a'}}
int args(struct P *p) { return two(p->a++, p->a++); }          // expected-error {{multiple unsequenced modifications to 'p->a'}}
int element(int i, int j) {
  int a[2] = {1, 2};
  return a[i]++ + a[j]; // expected-error {{unsequenced modification and access to 'a[i]'}}
}
void self(struct P *p) { p->a = p->a++ + 1; } // expected-error {{multiple unsequenced modifications to 'p->a'}}

int otherField(struct P *p) { return p->a++ + p->b; }
int otherType(struct P *p, char *c) { return p->a++ + *c; }
void push(struct P *p, int v) { p->buf[p->n++] = v; }
int constants(void) {
  int a[2] = {1, 2}, b[2] = {1, 2};
  return a[0]++ + a[1] + b[0];
}
int variables(struct P x, struct P y) { return x.a++ + y.a; }
int sequenced(struct P *p) { return p->a++ && p->a; }
void same(struct P *p, struct P *r) { p->a = r->a = 0; }
void called(struct P *p) { p->a = two(p->a++, 1); }
void update(struct P *p) { p->a = p->a + 1; }

struct L { int *_Nullable p; struct L *_Nullable next; };
// '_Take' has finished storing before its value is used, like a call.
void moved(struct L *a, struct L *b) { a->p = __builtin_safec_take(b->p); }
int *_Nullable pair(int *_Nullable x, int *_Nullable y);
int *_Nullable both(struct L *a, struct L *b) {
  return pair(__builtin_safec_take(a->p), __builtin_safec_take(b->p)); // expected-error {{multiple unsequenced modifications to 'a->p'}}
}
