// Two variables of one name, in one macro, are at one place in the file. The
// ownership checker must know them apart: each has its own block and its own
// owner.
// REQUIRES: system-darwin
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify %t/ok.c
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %t/bad.c

//--- ok.c
// expected-no-diagnostics
#include <safec.h>
#include <stdlib.h>
#define TWICE(r) \
  { char *_Owned _Nullable p = malloc(4); if (p) { p[0] = 1; r += p[0]; } free(p); } \
  { char *_Owned _Nullable p = malloc(8); if (p) { p[7] = 2; r += p[7]; } free(p); }
int twice(void) { int r = 0; TWICE(r) return r; }

#define NESTED(r) \
  { int x = 1; int *q = &x; { int x = 2; int *q = &x; r += *q; } r += *q; }
int nested(void) { int r = 0; NESTED(r) return r; }

int shadowed(int *p) { int r = *p; { int y = 3; int *p = &y; r += *p; } return r + *p; }

//--- bad.c
#include <safec.h>
#include <stdlib.h>
#define FREE_ONE \
  { char *_Owned _Nullable p = malloc(4); free(p); } \
  { char *_Owned _Nullable p = malloc(8); if (p) p[0] = 1; }
void leaks_second(void) {
  FREE_ONE
} // expected-error {{'p' still owns memory when the function returns}}
#define FREE_TWICE \
  { char *_Owned _Nullable p = malloc(4); free(p); } \
  { char *_Owned _Nullable p = malloc(8); free(p); free(p); }
void frees_second_twice(void) {
  FREE_TWICE // expected-error {{'p' is freed after it was freed}}
}
#define INNER(r) \
  { int x = 1; int *q = &x; { int x = 2; q = &x; } r += *q; }
int outlives(void) {
  int r = 0;
  INNER(r) // expected-error {{'q' outlives 'x'}}
  return r;
}
int shadowed(int *p) {
  { char *_Owned _Nullable p = malloc(4); if (p) p[0] = 1; }
  return *p; // expected-error {{'p' still owns memory when the function returns}}
}
