// Under -fsafe-cxx, an operation the compiler can see is undefined is an
// error: division by a constant zero and a shift by a constant too large
// (which would only trap at run time), dereferencing a null pointer constant,
// and converting a floating constant outside an integer type's range.
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -Wno-division-by-zero -Wno-shift-count-overflow -Wno-null-dereference -verify %s
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -D__unsafe= -verify=plain %s

int divide(int x) {
  return x / 0; // expected-error {{division by zero is undefined}} plain-warning {{division by zero is undefined}}
}

int remainder(int x) {
  return x % 0; // expected-error {{remainder by zero is undefined}} plain-warning {{remainder by zero is undefined}}
}

int shift(int x) {
  return x << 40; // expected-error {{shift count >= width of type}} plain-warning {{shift count >= width of type}}
}

int null() {
  return *static_cast<int *>(nullptr); // expected-error {{indirection of non-volatile null pointer will be deleted, not trap}} expected-note {{consider using __builtin_trap()}} plain-warning {{indirection of non-volatile null pointer will be deleted, not trap}} plain-note {{consider using __builtin_trap()}}
}

int outOfRange() {
  int x = 1e20; // expected-error {{implicit conversion of out of range value from 'double' to 'int' is undefined}} plain-warning {{implicit conversion of out of range value from 'double' to 'int' is undefined}}
  return x;
}

// Dropping a fraction is defined: still a warning.
int fraction() {
  int x = 1.5; // expected-warning {{implicit conversion from 'double' to 'int' changes value from 1.5 to 1}} plain-warning {{implicit conversion from 'double' to 'int' changes value from 1.5 to 1}}
  return x;
}

// Wraps under -fwrapv, which -fsafe-cxx sets: a warning only.
int overflow() {
  return 2147483647 + 1; // expected-warning {{overflow in expression}} plain-warning {{overflow in expression}}
}

__unsafe int vouched(int x) {
  return x / 0; // expected-warning {{division by zero is undefined}} plain-warning {{division by zero is undefined}}
}
