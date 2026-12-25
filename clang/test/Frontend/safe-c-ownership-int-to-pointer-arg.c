// A pointer made from an integer and passed straight to memcpy, or to a
// function of a legacy header, has no earlier pointer type for the ownership
// check to look at. It used to crash there.
// RUN: rm -rf %t && split-file %s %t
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety -fnullability-default=nonnull -triple arm64-apple-macosx13 \
// RUN:   -mllvm -safe-c-ownership=true -include safec.h -I %t -verify -verify-ignore-unexpected=note %t/use.c

//--- leg.h
#pragma clang safe_c legacy
extern void ext(void *p);

//--- use.c
#include "leg.h"
void copy(unsigned long a, unsigned long b, unsigned long n) {
  __unsafe {
    __builtin_memcpy(__unsafe_forge_bidi_indexable(void *, a, n),
                     __unsafe_forge_bidi_indexable(const void *, b, n), n);
  }
}
void legacy(unsigned long x) {
  [[clang::suppress("safe-c")]] { ext((void *)x); } // expected-error {{'ext' has no ownership contract}}
}
