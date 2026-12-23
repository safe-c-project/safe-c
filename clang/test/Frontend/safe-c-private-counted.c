// A '_Private' struct may hold a counted pointer: its count is read inside
// '__unsafe' with the pointer, and neither field is used outside it.
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify %s
// expected-note@* 0+ {{stopped the ownership check}}
#include <safec.h>
#include <stddef.h>
struct _Private box { size_t cap; unsigned char *_Nullable __counted_by(cap) mem; };
__unsafe unsigned char first(struct box *b) { return b->mem && b->cap ? b->mem[0] : 0; }
unsigned char use(struct box *b) { return first(b); }
unsigned char mem(struct box *b) { return b->mem ? b->mem[0] : 0; } // expected-error 2 {{'mem' is a field of 'box', which is '_Private'}}
size_t cap(struct box *b) { return b->cap; } // expected-error {{'cap' is a field of 'box', which is '_Private'}}
