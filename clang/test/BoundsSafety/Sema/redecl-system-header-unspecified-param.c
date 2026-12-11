// RUN: %clang_cc1 -fsyntax-only -fbounds-safety -verify %s

// A redeclaration in a system header leaves an unannotated pointer parameter
// unspecified, and the merge takes the earlier declaration's pointer kind.
// It took the new declaration's own (unspecified) kind instead, so with a
// dependent count in the result the two types differed: "conflicting types"
// (glibc's realloc after safec.h's).

// expected-no-diagnostics

#include <ptrcheck.h>
typedef __SIZE_TYPE__ size_t;

void *__sized_by_or_null(n) my_realloc(void *p, size_t n);

# 1 "sys.h" 1 3
void *my_realloc(void *p, size_t n);
