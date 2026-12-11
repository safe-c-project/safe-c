// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety \
// RUN:   -fnullability-default=nonnull -include safec.h -verify %s
// A slice of a local array passed as a string is judged as the array: its
// terminator is checked before the call, and nothing the callee can reach
// writes to the array (issue 8: inih passed 'line + off').
#include <stddef.h>
typedef void (*cb_t)(void *_Nullable u, const char *s _Noescape);

void slices(cb_t cb, void *_Nullable u, size_t off) {
  char buf[16] = "hello";
  cb(u, buf);
  cb(u, buf + off);
  cb(u, &buf[off]);
  cb(u, buf + 1 + off);
}

char gbuf[16];
void global_slice(cb_t cb, void *_Nullable u, size_t off) {
  cb(u, gbuf + off); // expected-error {{this buffer is checked for its terminator before the call}}
}

typedef void (*cb2_t)(const char *s _Noescape, char *w);
void other_arg_reaches(cb2_t cb, size_t off) {
  char buf[16] = "hello";
  cb(buf + off, buf); // expected-error {{this buffer is checked for its terminator before the call}}
}
