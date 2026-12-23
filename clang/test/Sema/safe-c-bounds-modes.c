// A function's bounds are checked in one way. With two annotations one of them was
// dropped without a word, and that could be the proof.
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -triple aarch64-linux-gnu -verify %s
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety -fsafe-c-bounds=proven \
// RUN:   -fnullability-default=nonnull -include safec.h -triple aarch64-linux-gnu -verify %s

__bounds_proven __bounds_unproven int a(int n) { return n; } // expected-error {{'a' has two bounds annotations, '__bounds_proven' and '__bounds_unproven', and only '__bounds_unproven' would be used}}
__bounds_unproven __bounds_proven int b(int n) { return n; } // expected-error {{'b' has two bounds annotations, '__bounds_proven' and '__bounds_unproven'}}
__bounds_proven __unsafe _No_bounds_checks int c(int n) { return n; } // expected-error {{'c' has two bounds annotations, '__bounds_proven' and '_No_bounds_checks', and only '_No_bounds_checks' would be used}}
__bounds_unproven __unsafe _No_bounds_checks int d(int n) { return n; } // expected-error {{'d' has two bounds annotations, '__bounds_unproven' and '_No_bounds_checks'}}

// The annotation on a declaration holds for the definition too.
__bounds_proven int e(int n);
__bounds_unproven int e(int n) { return n; } // expected-error {{'e' has two bounds annotations, '__bounds_proven' and '__bounds_unproven'}}

__bounds_proven int f(int n);
__bounds_proven int f(int n) { return n; }
__bounds_unproven int g(int n) { return n; }
__unsafe _No_bounds_checks int h(int n) { return n; }
