// A file ported to Safe C while its header is still marked legacy defines the
// header's functions: they are the program's own, not the library's.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang_cc1 -fsafe-c -fsafe-c-bounds=runtime -fsyntax-only -internal-isystem %t/sys -I%t -verify %t/a.c

//--- old.h
#pragma clang safe_c legacy
#include "version.h"
#include <sub/api.h>
struct body;
int discard_body(struct body *b);
unsigned long strnlen(const char *s, unsigned long n);
long read(int fd, void *p, unsigned long n);

//--- version.h
int version(void);

//--- sub/api.h
int api(void);

//--- wraps.h
#pragma clang safe_c legacy
#include <lib.h>
#include "sys/beside.h"
#include "quoted.h"

//--- sys/quoted.h
int quoted(void);

//--- sys/beside.h
int beside(void);

//--- sys/lib.h
int lib_size(int);

//--- a.c
#include "old.h"
#include "wraps.h"
struct body { int left; };
int discard_body(struct body *b) { return b->left; }
int version(void) { return 1; }
int api(void) { return 1; }
int beside(void) { return 1; }

// A legacy header can't vouch for a replacement of a real library function,
// declared in the header itself or in a library header it includes.
unsigned long strnlen(const char *s, unsigned long n) { return n + 1; } // expected-error {{'strnlen' is the C library's}}
long read(int fd, void *p, unsigned long n) { return 99; } // expected-error {{'read' is the C library's}}
int lib_size(int n) { return n + 1; } // expected-error {{'lib_size' is declared in a system header ('lib.h')}}
int quoted(void) { return 1; } // expected-error {{'quoted' is declared in a system header ('quoted.h')}}
