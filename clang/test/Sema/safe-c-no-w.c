// RUN: %clang_cc1 -fsyntax-only -triple arm64-apple-macosx -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -w -verify %s
// -w turns off warnings, and a Safe C error that Clang reports as a warning
// is not one of them.

int twice(int i) {
  return i++ + i++; // expected-error {{multiple unsequenced modifications to 'i'}}
}
int shifted(int x) {
  return x << 40; // expected-error {{shift count >= width of type}}
}
