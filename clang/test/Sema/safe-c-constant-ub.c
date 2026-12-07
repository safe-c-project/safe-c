// Under -fsafe-c, an operation the compiler can see is undefined is an error:
// division by a constant zero, a shift by a constant too large, a constant
// index outside an array (which would only trap at run time), dereferencing a
// null pointer constant, converting a floating constant outside an integer
// type's range, and two unsequenced writes to one object.
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -Wno-division-by-zero -Wno-shift-count-overflow \
// RUN:   -Wno-null-dereference -Wno-literal-conversion -Wno-array-bounds -Wno-unsequenced -verify %s
// RUN: %clang_cc1 -fsyntax-only -verify=plain %s

int divide(int x) {
  return x / 0; // expected-error {{division by zero is undefined}} plain-warning {{division by zero is undefined}}
}

int shift(int x) {
  return x << 40; // expected-error {{shift count >= width of type}} plain-warning {{shift count >= width of type}}
}

int null(void) {
  return *(int *)0; // expected-error 2 {{indirection of non-volatile null pointer will be deleted, not trap}} expected-note 2 {{consider using __builtin_trap()}} plain-warning {{indirection of non-volatile null pointer will be deleted, not trap}} plain-note {{consider using __builtin_trap()}}
}

int outOfRange(void) {
  int x = 1e20; // expected-error {{implicit conversion of out of range value from 'double' to 'int' is undefined}} plain-warning {{implicit conversion of out of range value from 'double' to 'int' is undefined}}
  return x;
}

int pastEnd(void) {
  int a[3] = {1, 2, 3}; // expected-note {{array 'a' declared here}} plain-note {{array 'a' declared here}}
  return a[5]; // expected-error {{array index 5 is past the end of the array (that has type 'int[3]')}} plain-warning {{array index 5 is past the end of the array (that has type 'int[3]')}}
}

int unsequenced(int i) {
  i = i++ + 1; // expected-error {{multiple unsequenced modifications to 'i'}} plain-warning {{multiple unsequenced modifications to 'i'}}
  return i;
}

int inUnsafe(void) {
  int a[3] = {1, 2, 3}; // plain-note {{array 'a' declared here}}
  [[clang::suppress("safe-c")]] { return a[5]; } // plain-warning {{array index 5 is past the end}}
}
