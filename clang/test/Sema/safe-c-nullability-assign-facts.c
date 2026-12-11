// A null test keeps its fact through an assignment: every target of a
// chained assignment tested in a condition, and a variable stepped to a
// member that was just tested (e = e->left). Found porting SQLite.
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -verify %s

struct K { int n; };
struct C { struct K *_Nullable _Static key; };
struct E { struct E *_Nullable _Static left; struct E *_Nullable _Static right; };
struct N { struct N *_Nullable _Static next; };
int use(struct K *p);
void usee(struct E *e);
void usen(struct N *n);
void clobber(struct E *e);
struct K *_Nullable maybe(void);

// expected-note@* 0+ {{add a null check}}

int chained(struct C *c, struct K *_Nullable src) {
  struct K *_Nullable k;
  if ((c->key = k = src) != 0)
    return use(k) + use(c->key);
  return 0;
}

int chained_truth(struct C *c, struct K *_Nullable src) {
  struct K *_Nullable k;
  struct K *_Nullable j;
  while ((c->key = j = k = src))
    return use(k) + use(j);
  return 0;
}

int chained_negated(struct K *_Nullable src) {
  struct K *_Nullable k, *_Nullable j;
  if ((j = k = src) == 0)
    return use(k); // expected-error {{passing nullable pointer to nonnull parameter}}
  return use(k);
}

int chained_reassigned(struct K *_Nullable src) {
  struct K *_Nullable k, *_Nullable j;
  if ((j = k = src) != 0) {
    k = maybe();
    return use(k); // expected-error {{passing nullable pointer to nonnull parameter}}
  }
  return 0;
}

// The outer store to e moves e, so e->left names another field afterwards.
void chained_root_moved(struct E *e, struct E *_Nullable src) {
  if ((e = e->left = src))
    usee(e->left); // expected-error {{passing nullable pointer to nonnull parameter}}
}

// The outer store to n->next moves what n->next->next is reached through.
void chained_through_moved(struct N *n, struct N *_Nullable src) {
  if (n->next && (n->next = n->next->next = src))
    usen(n->next->next); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void chained_goto(struct K *_Nullable src) {
  struct K *_Nullable k, *_Nullable j;
  if ((j = k = src) == 0)
    goto out;
  use(k);
out:
  use(k); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void chained_back_edge(struct K *_Nullable src, int n) {
  struct K *_Nullable k = 0, *_Nullable j;
  for (int i = 0; i < n; i++) {
    use(k); // expected-error {{passing nullable pointer to nonnull parameter}}
    if ((j = k = src) != 0) {
    }
  }
}

void chained_not_null_compare(struct K *_Nullable src, struct K *other) {
  struct K *_Nullable k, *_Nullable j;
  if ((j = k = src) != other)
    use(k); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void step(struct E *_Nullable e) {
  if (!e || !e->left)
    return;
  e = e->left;
  usee(e);
}

void step_member(struct N *n) {
  if (!n->next || !n->next->next)
    return;
  n->next = n->next->next;
  usen(n->next);
}

// The new e's left was never tested.
void step_then_member(struct E *_Nullable e) {
  if (!e || !e->left)
    return;
  e = e->left;
  usee(e->left); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void step_twice(struct E *_Nullable e) {
  if (!e || !e->left)
    return;
  e = e->left;
  e = e->left;
  usee(e); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void step_other_field(struct E *_Nullable e) {
  if (!e || !e->left)
    return;
  e = e->right;
  usee(e); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void step_after_store(struct E *_Nullable e, struct E *_Nullable src) {
  if (!e || !e->left)
    return;
  e->left = src;
  e = e->left;
  usee(e); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void step_member_untested(struct N *n) {
  if (!n->next)
    return;
  n->next = n->next->next;
  usen(n->next); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void step_goto(struct E *_Nullable e) {
  if (!e)
    return;
  if (!e->left)
    goto use;
  e = e->left;
use:
  usee(e->left); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void step_loop(struct E *_Nullable e, int n) {
  if (!e || !e->left)
    return;
  for (int i = 0; i < n; i++)
    e = e->left; // expected-error {{dereference of nullable pointer}}
  usee(e); // expected-error {{passing nullable pointer to nonnull parameter}}
}

void step_through_fnptr(struct E *_Nullable e, void (*fp)(struct E *)) {
  if (!e || !e->left)
    return;
  e = e->right;
  fp(e); // expected-error {{passing nullable pointer to nonnull parameter}}
}
