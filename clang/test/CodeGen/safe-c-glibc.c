// Safe C against a libc whose headers say nothing about sizes (glibc, musl).
// safec.h restates the functions Safe C trusts, with Apple's annotations, and
// the driver includes it first, so its declarations come before the libc's
// (issues 5, 6 and 7 of safe-c-project/safe-c).
// RUN: %clang -target aarch64-linux-gnu -fsafe-c -fsyntax-only -nostdlibinc \
// RUN:   -isystem %S/Inputs/safe-c-glibc/usr/include -DSEMA \
// RUN:   -Xclang -verify=sema -Xclang -verify-ignore-unexpected=note %s
// At -O2 glibc's headers add inline stdio functions Safe C refuses; safec.h
// turns them off (__NO_INLINE__), as at -O0.
// RUN: %clang -target aarch64-linux-gnu -fsafe-c -fsyntax-only -nostdlibinc \
// RUN:   -isystem %S/Inputs/safe-c-glibc/usr/include -O2 -DINLINE -Xclang -verify=inline %s
// The ownership checker runs only on a function body without Sema errors.
// RUN: %clang -target aarch64-linux-gnu -fsafe-c -fsyntax-only -nostdlibinc \
// RUN:   -isystem %S/Inputs/safe-c-glibc/usr/include -DOWN \
// RUN:   -Xclang -verify=own -Xclang -verify-ignore-unexpected=note %s
// RUN: %clang -target aarch64-linux-gnu -fsafe-c -S -emit-llvm -o - -nostdlibinc \
// RUN:   -isystem %S/Inputs/safe-c-glibc/usr/include -DCODEGEN %s | FileCheck %s
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>

// A library function is not defined in Safe C, so no link-time type marker is
// referenced for it (issue 5: every call to strlen failed to link).
// CHECK-NOT: __safec_type_differs_or_defined_without_safe_c.strlen
size_t len(const char *s) { return strlen(s); }

// strdup's result is a string (issue 5); realloc merges with the libc's
// declaration (an unannotated pointer parameter took the new declaration's
// kind, so the two conflicted).
int dup(void) {
  char *_Owned _Nullable __null_terminated s = strdup("hi");
  char *_Owned _Nullable p = malloc(4);
  if (p) {
    char *_Owned _Nullable q = realloc(p, 8);
    if (!q)
      free(p);
    free(q);
  }
  free(s);
  return 0;
}

#ifdef SEMA
// Sizes are tied to buffers (issue 6).
void sizes(FILE *f) {
  char b[4];
  snprintf(b, 64, "%s", "0123456789"); // sema-error {{with count value of 64 always fails}}
  fgets(b, 64, f);                     // sema-error {{with count value of 64 always fails}}
  fread(b, 1, 16, f);                  // sema-error {{always fails}}
  char c[3] = {'a', 'b', 'c'};
  char *_Owned _Nullable d = strndup(c, 16); // sema-error {{with count value of 16 always fails}}
  free(d);
}

// select reads nfds bits of each fd_set.
int sel(void) {
  fd_set s = {{0}};
  return select(5000, &s, 0, 0, 0); // sema-error {{select}}
}

#endif

#ifdef OWN
// readdir's entry lives in its DIR (issue 7).
static size_t name_len(const struct dirent *e, DIR *_Owned d) {
  closedir(d);
  return strlen(e->d_name);
}
int dir(void) {
  DIR *_Owned _Nullable d = opendir(".");
  if (!d)
    return 1;
  struct dirent *_Nullable e = readdir(d);
  if (!e) {
    closedir(d);
    return 1;
  }
  return name_len(e, d) > 0; // own-error {{'e' is passed to 'name_len'}}
}
#endif

#ifdef INLINE
// inline-no-diagnostics
#ifndef __NO_INLINE__
#error glibc's inline functions are on
#endif
#endif
