// A cast in an '__unsafe { }' block is accepted: the block vouches for the
// type. How long the object lives is still followed, through the cast and
// through a statement expression, whose value is a local with no name.
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s
#include <safec.h>
#include <stdlib.h>
struct s { int a; int b; };
#define READ_AS_INT(p) ({ int __v; __unsafe { __v = *(volatile int *)(unsigned long)(p); } __v; })
#define CONTAINER(ptr) ({ \
    struct s *__r; \
    __unsafe { __r = __unsafe_forge_single(struct s *, (unsigned long)(ptr) - __builtin_offsetof(struct s, b)); } \
    __r; })
#define ID(p) ({ int *__a = (p); __a; })

int read_as_int(unsigned long *p) { return READ_AS_INT(p); }
struct s *container(int *p) { return CONTAINER(p); }
int *same(int *a) { return ID(a); }
int in_loop(int *__counted_by(3) a) {
  int s = 0;
  for (int i = 0; i < 3; i++) {
    int *q = ({ int *r = &a[i]; r; });
    s += *q;
  }
  return s;
}

int freed_cast(void) {
  struct s *_Owned p = calloc(1, sizeof *p);
  if (!p) return 0;
  int *q;
  __unsafe { q = __unsafe_forge_single(int *, (unsigned long)p); }
  free(p);
  return *q; // expected-error {{'q' is read after it was freed}}
}
int freed_container(void) {
  struct s *_Owned p = calloc(1, sizeof *p);
  if (!p) return 0;
  struct s *q = CONTAINER(&p->b);
  free(p);
  return q->a; // expected-error {{'q' is used after it was freed}}
}
int freed_value(void) {
  int *_Owned p = calloc(1, sizeof *p);
  if (!p) return 0;
  int *q = ({ int *r = p; r; });
  free(p);
  return *q; // expected-error {{'q' is read after it was freed}}
}
int inner_local(void) {
  int *q = ({ int x = 1; int *r = &x; r; }); // expected-error {{'({...})' outlives 'x'}}
  return *q;
}
int nested_macros(void) {
  int *q = ({ int y = 2; ID(&y); }); // expected-error {{'({...})' outlives 'y'}}
  return *q;
}
int *returned_local(void) {
  int x = 1;
  return ({ int *r = &x; r; }); // expected-error {{this returns a pointer to 'x'}}
}
int leaked(void) {
  int *q = ({ int *_Owned r = calloc(1, sizeof *r); r; });
  return q != 0; // expected-error {{'r' still owns memory}}
}
void freed_borrow(int *p) {
  __unsafe { free((void *)(unsigned long)p); } // expected-error {{this is a borrow, not an owner}}
}
int two_sources(int *p, int *q) {
  int *r;
  __unsafe { r = __unsafe_forge_single(int *, (unsigned long)p ^ (unsigned long)q); } // expected-error {{cannot tell which pointer this number came from}}
  return *r;
}
