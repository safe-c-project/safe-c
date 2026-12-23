// When realloc returns null, the block it was given is still allocated: the
// caller frees it there, and only there.
// REQUIRES: system-darwin
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s
#include <stdlib.h>
#include <stdbool.h>
struct s { char *_Owned _Nullable buf; };
int freed_on_failure(void) {
  char *_Owned _Nullable p = malloc(8);
  if (!p) return 1;
  char *_Owned _Nullable q = realloc(p, 16);
  if (q == NULL) { free(p); return 2; }
  free(q);
  return 0;
}
char *_Owned _Nullable __sized_by_or_null(8) kept_on_failure(char *_Owned __sized_by(8) p) {
  char *_Owned _Nullable q = realloc(p, 16);
  if (q) return q;
  p[0] = 0;
  return p;
}
void in_a_loop(void) {
  char *_Owned _Nullable p = malloc(1);
  for (size_t n = 2; p && n < 64; n *= 2) {
    char *_Owned _Nullable q = realloc(p, n);
    if (!q) { free(p); return; }
    p = _Take(q);
  }
  free(p);
}
void until_it_fails(size_t n) {
  char *_Owned _Nullable p = malloc(1);
  while (p && n < 64) {
    char *_Owned _Nullable q = realloc(p, n);
    if (!q) break;
    p = _Take(q);
    n *= 2;
  }
  free(p);
}
void lost_in_a_loop(size_t n) {
  char *_Owned _Nullable p = malloc(1);
  while (p && n < 64) {
    char *_Owned _Nullable q = realloc(p, n);
    if (!q) return; // expected-error {{'p' still owns memory when the function returns}}
    p = _Take(q);
    n *= 2;
  }
  free(p);
}
bool grow(struct s *s, size_t n) {
  char *_Owned _Nullable old = _Take(s->buf);
  char *_Owned _Nullable q = realloc(old, n);
  if (!q) { s->buf = _Take(old); return false; }
  s->buf = _Take(q);
  return true;
}
int leaks(void) {
  char *_Owned _Nullable p = malloc(8);
  if (!p) return 1;
  char *_Owned _Nullable q = realloc(p, 16);
  if (q == NULL) return 2; // expected-error {{'p' still owns memory when the function returns}}
  free(q);
  return 0;
}
void not_tested(void) {
  char *_Owned _Nullable p = malloc(8);
  if (!p) return;
  char *_Owned _Nullable q = realloc(p, 16);
  free(q);
} // expected-error {{'p' still owns its memory when the function returns if 'realloc' failed}}
void into_itself(void) {
  char *_Owned _Nullable p = malloc(8);
  if (!p) return;
  p = realloc(p, 16); // expected-error {{'p' still owns its memory when it is given another value}}
  free(p);
}
bool field_lost(struct s *s, size_t n) {
  s->buf = realloc(_Take(s->buf), n);
  return s->buf != NULL; // expected-error {{if 'realloc' fails, the block it was given is still allocated and nothing holds it}}
}
void freed_on_success(void) {
  char *_Owned _Nullable p = malloc(8);
  if (!p) return;
  char *_Owned _Nullable q = realloc(p, 16);
  if (q) { free(p); free(q); return; } // expected-error {{'p' is freed after it was passed to 'realloc'}}
  free(p);
}
__unsafe void empty(char *_Owned _Nullable *_Empties q) { free(_Take(*q)); }
void null_for_another_reason(void) {
  char *_Owned _Nullable p = malloc(8);
  if (!p) return;
  char *_Owned _Nullable __single q = realloc(p, 16);
  empty(&q);
  if (!q) free(p); // expected-error {{'p' is freed after it was passed to 'realloc'}}
}
void replaced(void) {
  char *_Owned _Nullable p = malloc(8);
  if (!p) return;
  char *_Owned _Nullable q = realloc(p, 16);
  free(q);
  q = malloc(4);
  if (!q) free(p); // expected-error {{'p' is freed after it was passed to 'realloc'}}
  free(q);
}
