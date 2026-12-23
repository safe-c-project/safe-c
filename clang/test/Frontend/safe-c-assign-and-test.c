// 'if ((p = malloc(n)) == NULL)': the value tested is the one 'p' now holds,
// not a use of a pointer that moved. A test after anything else has run is.
// REQUIRES: system-darwin
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s
#include <stdlib.h>
struct s { char *_Owned _Nullable buf; };
int eq(size_t n) {
  char *_Owned _Nullable p;
  if ((p = malloc(n)) == NULL) return 1;
  free(p);
  return 0;
}
int negated(size_t n) {
  char *_Owned _Nullable p;
  if (!(p = malloc(n))) return 1;
  free(p);
  return 0;
}
int not_null(size_t n) {
  char *_Owned _Nullable p;
  if ((p = malloc(n)) != NULL) free(p);
  return 0;
}
int two(size_t n) {
  char *_Owned _Nullable p = NULL, *_Owned _Nullable q = NULL;
  if ((p = malloc(n)) == NULL || (q = malloc(n)) == NULL) {
    free(p);
    free(q);
    return 1;
  }
  free(p);
  free(q);
  return 0;
}
int field(struct s *s, size_t n) {
  if (s->buf) return 0;
  if ((s->buf = malloc(n)) == NULL) return 1;
  return 0;
}
int regrown(size_t n) {
  char *_Owned _Nullable p = malloc(8), *_Owned _Nullable q;
  if (!p) return 1;
  if ((q = realloc(p, n)) == NULL) { free(p); return 1; }
  free(q);
  return 0;
}
int leaks(size_t n) {
  char *_Owned _Nullable p;
  if ((p = malloc(n)) == NULL) return 1;
  return 0; // expected-error {{'p' still owns memory when the function returns}}
}
int leaks_when_set(size_t n) {
  char *_Owned _Nullable p;
  if ((p = malloc(n)) != NULL) return 1; // expected-error {{'p' still owns memory when the function returns}}
  return 0;
}
int regrown_leaks(size_t n) {
  char *_Owned _Nullable p = malloc(8), *_Owned _Nullable q;
  if (!p) return 1;
  if ((q = realloc(p, n)) == NULL) return 1; // expected-error {{'p' still owns memory when the function returns}}
  free(q);
  return 0;
}
int freed_twice(size_t n) {
  char *_Owned _Nullable p = malloc(8), *_Owned _Nullable q;
  if (!p) return 1;
  if ((q = realloc(p, n)) != NULL) { free(p); } // expected-error {{'p' is freed after it was passed to 'realloc'}}
  free(q);
  return 0;
}
int moved_on(size_t n) {
  char *_Owned _Nullable p = malloc(n), *_Owned _Nullable q;
  q = p;
  free(q);
  return p == NULL; // expected-error {{'p' is compared after it was moved}}
}
