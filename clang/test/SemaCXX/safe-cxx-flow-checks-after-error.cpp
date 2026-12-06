// One ordinary error must not switch off the lifetime checks for the function
// bodies after it (the same switch as in Safe C, see
// Sema/safe-c-flow-checks-after-error.c): a body with no error of its own is
// still checked, and a note counts the bodies that were not.
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -Wno-return-stack-address -verify=expected,broken %s
// RUN: %clang_cc1 -std=c++20 -fsyntax-only -fsafe-cxx -Wno-return-stack-address -verify -DFIXED %s

int &before() {
  int local = 1;
  return local; // expected-error {{stack memory associated with local variable 'local' is returned}} expected-note {{returned here}}
}

#ifndef FIXED
int broken() { return undeclared; } // broken-error {{use of undeclared identifier 'undeclared'}}
#endif

const int &after() {
  int local = 2;
  const int &r = local; // expected-error {{stack memory associated with local variable 'local' is returned}}
  return r; // expected-note {{returned here}}
}

// broken-note@* {{1 function body with errors was not checked for nullable pointers, locks or lifetimes, and may have more errors}}
