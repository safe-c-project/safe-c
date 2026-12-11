// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -verify %s
// RUN: not %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h \
// RUN:   -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s
// The '__counted_by' fix-it is on a note at the declaration, so neither note
// prints the other's lines (issue 8: jsmn showed line 269 under line 292).

int sum(int *tokens, unsigned n) { // expected-note {{declare the length here}}
  int s = 0;
  for (unsigned i = 0; i < n; i++)
    s += tokens[i]; // expected-error {{array subscript on single pointer 'tokens'}} \
                    // expected-note {{if 'tokens' points to an array}}
  return s;
}
// CHECK: fix-it:"{{.*}}":{9:14-9:14}:"__counted_by(n) "
