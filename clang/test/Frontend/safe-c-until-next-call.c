// '_Until_next_call' gives any library the contract the compiler's table
// gives getenv: the result is valid until the next call, unless that call
// only reads.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang -fsafe-c -isystem %t/sys -I %t/types -fsyntax-only -Xclang -verify %t/a.c

//--- sys/dl.h
const char *dl_last_error(void);
int dl_open(const char *name);
struct dl;
struct dl *dl_new(void);
const char *dl_name(struct dl *d);
const char *dl_close(struct dl *d);

//--- types/dl_types.h
#include <dl.h>
#pragma clang safe_c types
const char *_Nullable dl_last_error(void) _Until_next_call;
const char *_Nullable dl_name(struct dl *d) _Until_next_call;
const char *_Nullable dl_close(struct dl *_Owned d) _Until_next_call;
int dl_open(const char *name __attribute__((noescape)));
struct dl *_Owned _Nullable dl_new(void);

//--- a.c
#include "dl_types.h"
#include <stdio.h>
#include <string.h>
int ok(void) {
  const char *_Nullable e = dl_last_error();
  return e && strcmp(e, "none") != 0 && strlen(e) > 2;
}
int stale(void) {
  const char *_Nullable e = dl_last_error(); // expected-note {{'e' is set here}}
  (void)dl_open("libz.dylib");
  return e != NULL; // expected-error {{'e' is compared after a later call, which may reuse the library's buffer}}
}
// Its arguments are checked as any call's: an '_Owned' one is given away.
int closed(void) {
  struct dl *_Owned _Nullable d = dl_new();
  if (!d)
    return 0;
  (void)dl_close(d); // expected-note 0+ {{}}
  const char *_Nullable n = dl_name(d); // expected-error {{'d' is}} expected-note 0+ {{}}
  return n != NULL;
}
// A function of the program with a body says what it returns.
const char *mine(void) _Until_next_call;
const char *mine(void) { return "x"; } // expected-error {{'_Until_next_call' is for a library function whose body the compiler does not see}}
