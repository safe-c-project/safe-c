// A struct ending in a flexible array member, initialized without writing the
// array: C ignores the array there (C11 6.7.9p9), so there is nothing to count
// (issue 34). Arrays that are written are still checked.
// RUN: %clang_cc1 -std=gnu23 -fsyntax-only -fsafe-c -fbounds-safety -verify %s

struct hdr { unsigned long len; int level; int type; unsigned char data[]; }; // expected-note {{initialized flexible array member 'data' is here}}

int only_empty(void) {
  union { struct hdr align; char bytes[128]; } ctl = {};
  return ctl.bytes[0];
}

int in_union(void) {
  union { struct hdr a; long b; } u = {{0}};
  return (int)u.b;
}

int plain(void) {
  struct hdr h = {0};
  return h.level;
}

// Without a count the array has no elements, so any index into it traps.
int index_it(struct hdr *p, int i) {
  return p->data[i]; // expected-error {{this array has no length, so every access to its elements fails at run time}}
}

struct c { int n; int d[] __attribute__((counted_by(n))); }; // expected-note 2 {{initialized flexible array member 'd' is here}}
struct c ok = {2, {1, 2}};
struct c none = {3}; // expected-error {{flexible array member is initialized with 0 elements, but count value is initialized to 3}}
struct c wrong = {3, {1, 2}}; // expected-error {{flexible array member is initialized with 2 elements, but count value is initialized to 3}}
struct hdr written = {0, 0, 0, {1}}; // expected-error {{flexible array member is initialized without a count}}

struct counted { int n; int d[] __attribute__((counted_by(n))); };
int index_counted(struct counted *p, int i) { return i < p->n ? p->d[i] : 0; }
