// RUN: %clang_cc1 -fsyntax-only -fbounds-safety -verify -verify-ignore-unexpected=note %s

// The refused conversion leaves the argument as 'unsigned char *'. Folding the
// strcmp for the if condition used to assert that both strings were 'char'.

#include <ptrcheck.h>

int strcmp(const char *__null_terminated a, const char *__null_terminated b);

int f(void) {
  unsigned char t[5] = "qt  ";
  if (strcmp(t, "qt  ")) // expected-error{{passing 'unsigned char[5]' to parameter of incompatible type}}
    return 1;
  return 0;
}
