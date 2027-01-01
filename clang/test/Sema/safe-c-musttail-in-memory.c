// RUN: %clang_cc1 -triple arm64-apple-macos14 -fsyntax-only -fsafe-c -fbounds-safety -include safec.h -verify %s
// RUN: %clang_cc1 -triple x86_64-linux-gnu -fsyntax-only -fsafe-c -fbounds-safety -include safec.h -verify %s
// RUN: %clang_cc1 -triple x86_64-pc-windows-msvc -fsyntax-only -fsafe-c -fbounds-safety -include safec.h -verify=expected,win %s

struct big { int a[10]; };
struct pair { long long a, b; };
int use_big(struct big b);
int use_pair(struct pair p);
int big(struct big b) {
  __attribute__((musttail)) return use_big(b); // expected-error {{'musttail' with an argument of type 'struct big' is not implemented in Safe C}}
}
int pair(struct pair p) {
  __attribute__((musttail)) return use_pair(p); // win-error {{'musttail' with an argument of type 'struct pair' is not implemented in Safe C}}
}
