// RUN: %clang -fsafe-c -fsafe-c-bounds=runtime -Xclang -verify -Xclang -verify-ignore-unexpected=note -fsyntax-only %s
// REQUIRES: system-darwin

// Library calls that are undefined for some values (C23 J.2 items 167 and 170).
#include <stdio.h>
#include <time.h>

int numbers(const char *__null_terminated s) {
  int a = 0;
  unsigned char b = 0;
  unsigned x = 0;
  long l = 0;
  float f = 0;
  int n = sscanf(s, "%d", &a);    // expected-error {{at most 9 characters}}
  n += sscanf(s, "%10d", &a);     // expected-error {{at most 9 characters}}
  n += sscanf(s, "%3hhu", &b);    // expected-error {{at most 2 characters}}
  n += sscanf(s, "%9x", &x);      // expected-error {{at most 8 characters}}
  n += sscanf(s, "%9d %2hhu %8x %18ld %f %*d", &a, &b, &x, &l, &f);
  return n;
}

size_t times(char *__counted_by(n) b, size_t n, const struct tm *t, const char *__null_terminated f) {
  size_t r = strftime(b, n, "%Y-%m-%dT%H:%M:%S%z %Ey %Od %%", t);
  r += strftime(b, n, "%Q", t);  // expected-error {{'%Q' is not a conversion}}
  r += strftime(b, n, "%Ed", t); // expected-error {{'%Ed' is not a conversion}}
  r += strftime(b, n, "100%", t); // expected-error {{'%' is not a conversion}}
  return r + strftime(b, n, f, t); // expected-error {{the format is a string literal}}
}
