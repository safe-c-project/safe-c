// The value of a comma expression is its right operand as the flow knows it
// after the left one ran, so (check(p), p) is an expression that traps on
// null and is known non-null. Found porting SQLite (SQLITE_NN in conditions).
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -verify %s

struct S { int x; };
struct T { struct S *_Nullable _Static nl; struct S *_Nullable _Static nm; };
struct C { const char *_Nullable _Static z; };
struct D { struct C *_Static __counted_by(n) a; int n; };
struct S *_Nullable maybe(void);
void touch(struct T *t);
void uses(struct S *s);
void usez(const char *z);

// expected-note@* 0+ {{add a null check}}

#define NN(p) ((p) ? (void)0 : __builtin_trap())

int deref(struct T *t) { return (NN(t->nl), t->nl)->x; }
int in_condition(struct T *t, int a) { return a && (NN(t->nl), t->nl->x == 3); }
void argument(struct T *t) { uses((NN(t->nl), t->nl)); }
void local(struct S *_Nullable p) { uses((NN(p), p)); }

int other_field(struct T *t) {
  return (NN(t->nl), t->nm)->x; // expected-error {{dereference of nullable pointer}}
}
int not_checked(struct T *t) {
  return (touch(t), t->nl)->x; // expected-error {{dereference of nullable pointer}}
}
int reassigned(struct S *_Nullable p) {
  return (NN(p), p = maybe(), p)->x; // expected-error {{dereference of nullable pointer}}
}
int field_reassigned(struct T *t) {
  return (NN(t->nl), t->nl = maybe(), t->nl)->x; // expected-error {{dereference of nullable pointer}}
}
int checked_on_one_branch(struct T *t, int a) {
  return ((a ? NN(t->nl) : (void)0), t->nl)->x; // expected-error {{dereference of nullable pointer}}
}
void index_changed(struct D *d, int i) {
  usez((NN(d->a[i].z), i++, d->a[i].z)); // expected-error {{passing nullable pointer to nonnull parameter}}
}
void other_local(struct S *_Nullable p, struct S *_Nullable q) {
  uses((NN(p), q)); // expected-error {{passing nullable pointer to nonnull parameter}}
}
