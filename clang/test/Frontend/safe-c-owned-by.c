// '_Owned_by(f)' names the function that frees an owner; a plain '_Owned' is
// freed by 'free'. A block may only move to a place that says the same as the
// allocator that made it, so its free function is known wherever it goes.
// REQUIRES: system-darwin
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang -fsafe-c -I %t/types -isystem %t/sys -fsyntax-only -Xclang -verify %t/a.c
// RUN: %clang -fsafe-c -I %t/types -isystem %t/sys -fsyntax-only -Xclang -verify %t/pointer.c
// The mark is part of what two files must agree on.
// RUN: %clang -fsafe-c -c %t/def.c -o %t/def.o
// RUN: %clang -fsafe-c -c %t/use.c -o %t/use.o
// RUN: not %clang -fsafe-c %t/def.o %t/use.o -o %t/x 2>&1 | FileCheck %s
// CHECK: type_differs
// Other compilers see plain C.
// RUN: %clang -Wall -Werror -isystem %t/sys -fsyntax-only -include safec.h %t/plain.c

//--- sys/sec.h
typedef __SIZE_TYPE__ size_t;
void *sec_malloc(const size_t size) __attribute__((malloc));
void sec_free(void *ptr);
struct box { int n; };
struct box *box_new(void);
void box_free(struct box *b);

//--- types/sec.h
#include_next <sec.h>
#pragma clang safe_c types
void sec_free(void *_Owned _Nullable ptr);
void *_Owned _Nullable sec_malloc(const size_t size)
    __attribute__((malloc(sec_free, 1), alloc_size(1)));
void box_free(struct box *_Owned _Nullable b);
struct box *_Owned _Nullable box_new(void) __attribute__((malloc(box_free, 1)));

//--- def.c
#include <stdlib.h>
void take(char *_Owned _Nullable p) { free(p); }

//--- use.c
void other_free(char *_Owned _Nullable p);
void take(char *_Owned_by(other_free) _Nullable p);
int main(void) { take(0); return 0; }

//--- plain.c
#include <sec.h>
struct keys { unsigned char *_Owned_by(sec_free) _Nullable k; };
void drop(struct keys *s) { sec_free(s->k); }

//--- a.c
#include <sec.h>
#include <stdlib.h>
#define KEY unsigned char *_Owned_by(sec_free) _Nullable
#define BUF unsigned char *_Owned _Nullable
#define BOX struct box *_Owned _Nullable

// Kept in a field, passed, returned, through an out parameter.
struct keys { KEY k; BUF b; BOX x; };
void set(struct keys *s) { sec_free(_Take(s->k)); s->k = sec_malloc(8); }
void drop(KEY p) { sec_free(p); }
void drop_field(struct keys *s) { drop(_Take(s->k)); }
KEY make(void) { return sec_malloc(8); }
void made(void) { drop(make()); }
void refill(KEY *out) { sec_free(_Take(*out)); *out = sec_malloc(8); }
void one_path(int c) { BUF p = 0; if (c) p = sec_malloc(8); sec_free(p); }
void set_box(struct keys *s) { box_free(_Take(s->x)); s->x = box_new(); }
void set_buf(struct keys *s) { free(_Take(s->b)); s->b = malloc(8); }
// A free function of the program's own ends in 'free', so '_Owned' is right.
void name_free(char *_Owned _Nullable p) { free(p); }
char *_Owned _Nullable name_new(void) __attribute__((malloc(name_free, 1)));
char *_Owned _Nullable name_new(void) { return malloc(4); }
struct named { char *_Owned _Nullable n; };
void rename_it(struct named *s) { name_free(_Take(s->n)); s->n = name_new(); }

void e1(struct keys *s) { free(_Take(s->k)); } // expected-error {{this is declared as freed by 'sec_free', not 'free'}}
void e2(struct keys *s) { sec_free(_Take(s->b)); } // expected-error {{this is declared as freed by 'free', not 'sec_free'; if 'sec_free' frees it, declare it '_Owned_by(sec_free)'}}
void e3(struct keys *s) { sec_free(_Take(s->k)); s->k = malloc(8); } // expected-error {{this was made by 'malloc', so 'free' must free it, but the place it is stored in is freed by 'sec_free'}}
void e4(struct keys *s) { free(_Take(s->b)); s->b = sec_malloc(8); } // expected-error {{but the place it is stored in is freed by 'free'; mark it '_Owned_by(sec_free)'}}
void e5(void) { drop(malloc(8)); } // expected-error {{this was made by 'malloc', so 'free' must free it, but the parameter of 'drop' is freed by 'sec_free'}}
void e6(KEY p) { free(p); } // expected-error {{this is declared as freed by 'sec_free', not 'free'}}
BUF e7(void) { return sec_malloc(8); } // expected-error {{but this function's result is freed by 'free'; mark it '_Owned_by(sec_free)'}}
void e8(void) { free(make()); } // expected-error {{this is declared as freed by 'sec_free', not 'free'}}
void e9(int c) {
  BUF p = 0;
  if (c) p = sec_malloc(8); else p = malloc(8);
  free(p); // expected-error {{this comes from different allocators on different paths}}
}
void e10(int c) {
  BUF p = malloc(8);
  while (c--) {
    free(p); // expected-error {{this comes from different allocators on different paths}}
    p = sec_malloc(8);
  }
  free(p);
}
void e11(struct keys *s) { free(_Take(s->b)); s->b = _Take(s->k); } // expected-error {{this is declared as freed by 'sec_free', but the place it is stored in is freed by 'free'}}
void e12(struct keys *s) { box_free(_Take(s->x)); s->x = malloc(sizeof(struct box)); } // expected-error {{'malloc' made this library's struct}}
BOX lies(void) __attribute__((malloc(box_free, 1)));
BOX lies(void) { return malloc(sizeof(struct box)); } // expected-error {{but this function's result is freed by 'box_free'}}
void plain_out(BUF *out) { free(_Take(*out)); }
void e13(void) {
  unsigned char *__single _Owned_by(sec_free) _Nullable p = 0;
  plain_out(&p); // expected-error {{'plain_out' takes an owner freed by 'free', and this one is declared as freed by 'sec_free'}}
}
void e14(void) {
  unsigned char *__single _Owned _Nullable p = sec_malloc(1);
  plain_out(&p); // expected-error {{'plain_out' takes an owner freed by 'free', and this one is not}}
}

//--- pointer.c
#include <sec.h>
#include <stdlib.h>
void drop(unsigned char *_Owned_by(sec_free) _Nullable p) { sec_free(p); }
typedef void (*drop_buf)(unsigned char *_Owned _Nullable p);
void e15(void) { drop_buf d = drop; d(malloc(8)); } // expected-error {{different ownership or bounds annotations}} expected-note 0+ {{}}
// expected-note@* 0+ {{stopped the ownership check}}
