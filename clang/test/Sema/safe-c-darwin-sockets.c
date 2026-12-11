// Apple's SDK gives most libc functions their sizes but not the socket calls,
// so on Apple every recv/send was refused. Their sizes now come from
// safec-libc-darwin.apinotes there, as safec-libc.apinotes gives them
// elsewhere; a call is checked against them.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang_cc1 -isystem %t/sys -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety -fnullability-default=nonnull \
// RUN:   -mllvm -safe-c-redeclared=false -triple arm64-apple-macosx14 -verify %t/a.c
// RUN: %clang_cc1 -isystem %t/sys -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety -fnullability-default=nonnull \
// RUN:   -mllvm -safe-c-redeclared=false -triple x86_64-unknown-linux-gnu -verify %t/a.c

//--- sys/sys/socket.h
typedef __SIZE_TYPE__ size_t;
typedef long ssize_t;
ssize_t recv(int, void *, size_t, int);
ssize_t send(int, const void *, size_t, int);

//--- a.c
#include <sys/socket.h>
void f(int fd) {
  char b[8] = {0}; // expected-note {{'b' declared here}}
  recv(fd, b, sizeof b, 0);
  send(fd, b, sizeof b, 0);
  recv(fd, b, 9, 0); // expected-error {{passing array 'b' (which has 8 bytes) to parameter of type 'void *__single __sized_by(__safec_param2)' (aka 'void *__single') with size value of 9 always fails}}
}
