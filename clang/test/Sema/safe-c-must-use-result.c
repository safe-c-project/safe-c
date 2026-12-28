// The C library says nothing about fclose, fflush or rename, whose result is
// the only report that data did not reach the disk, and glibc says it about
// write, read or setuid only under _FORTIFY_SOURCE. The Safe C library notes
// (MustUseResult) give every libc the same list, as a warning.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang_cc1 -isystem %t/sys -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety -fnullability-default=nonnull \
// RUN:   -mllvm -safe-c-redeclared=false -triple arm64-apple-macosx14 -verify %t/a.c
// RUN: %clang_cc1 -isystem %t/sys -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety -fnullability-default=nonnull \
// RUN:   -mllvm -safe-c-redeclared=false -triple x86_64-unknown-linux-gnu -verify %t/a.c
// Without Safe C the notes do not load, and the same file has no warning.
// RUN: %clang_cc1 -isystem %t/sys -fsyntax-only -triple x86_64-unknown-linux-gnu -verify=plain %t/a.c

//--- sys/stdio.h
typedef struct FILE FILE;
int fclose(FILE *);
int fflush(FILE *);
int rename(const char *, const char *);
int fputs(const char *, FILE *);
void rewind(FILE *);

//--- sys/unistd.h
int fsync(int);
int setuid(unsigned);
int close(int);

//--- a.c
// plain-no-diagnostics
#include <stdio.h>
#include <unistd.h>
int save(FILE *f, int fd) {
  fflush(f);      // expected-warning {{the result of this C library call is not used, so a failure would go unnoticed; check it, or write '(void)' before the call to drop it on purpose}}
  fclose(f);      // expected-warning {{the result of this C library call is not used}}
  rename("a", "b"); // expected-warning {{the result of this C library call is not used}}
  fsync(fd);      // expected-warning {{the result of this C library call is not used}}
  setuid(0);      // expected-warning {{the result of this C library call is not used}}
  // Not on the list: glibc does not list them, and nearly every program drops them.
  fputs("x", f);
  close(fd);
  rewind(f);
  return 0;
}
int save_checked(FILE *f, int fd) {
  if (fflush(f) != 0) return -1;
  int r = fsync(fd);
  (void)fclose(f); // dropped on purpose
  return r ? r : rename("a", "b");
}
