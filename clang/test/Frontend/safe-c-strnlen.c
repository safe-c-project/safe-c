// strnlen stops at a 0 or at its limit, so it takes a string as well as a
// buffer of known size. A pointer to one char is neither.
// REQUIRES: system-darwin
// RUN: %clang -fsafe-c -fsafe-c-bounds=runtime -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s
// RUN: %clang -fsafe-c -O2 -DRUN %s -o %t && %t
#include <stdio.h>
#include <string.h>

static size_t limited(const char *__null_terminated s, size_t n) {
  return strnlen(s, n);
}
static size_t buffer(const char *__counted_by(n) b, size_t n) {
  return strnlen(b, n);
}
#ifndef RUN
size_t one(const char *__single p) {
  return strnlen(p, 64); // expected-error {{with count value of 64 always fails}} expected-note {{if this is a string, declare it '__null_terminated', and 'strnlen' takes it}}
}
size_t maybe(const char *__null_terminated _Nullable p) {
  return strnlen(p, 64); // expected-error {{passing nullable pointer to nonnull parameter}}
}
size_t other_end(const char *__terminated_by('x') p) {
  return strnlen(p, 64); // expected-error {{to parameter of incompatible type}}
}
size_t too_long(void) {
  char b[4] = {0};
  return strnlen(b, 8); // expected-error {{with count value of 8 always fails}}
}
#endif
int main(void) {
  char b[4] = {'a', 'b', 'c', 'd'};
  char t[__null_terminated 8] = "abc";
  if (limited("/mnt/data", 64) != 9 || limited("/mnt/data", 4) != 4)
    return 1;
  if (buffer(b, 4) != 4 || strnlen(b, 2) != 2)
    return 2;
  if (strnlen("abc", 64) != 3 || strnlen(t, 64) != 3)
    return 3;
  return 0;
}
