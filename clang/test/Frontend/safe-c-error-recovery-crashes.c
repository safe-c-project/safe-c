// RUN: rm -rf %t && split-file %s %t
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %t/forge.c
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %t/member.c
// RUN: %clang -fsafe-c -O2 -c -o %t/twice.o %t/twice.c
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %t/sync.c

//--- forge.c
// The address of a forge holds an error: it can't be evaluated.
#include <safec.h>
struct foo { int x; };
struct foo *address(int *p, int n) {
  __unsafe {
    return __unsafe_forge_single(struct foo *, (unsigned long)((void *)p + n) - 4); // expected-error {{is out of bounds}}
  }
}

//--- member.c
// One error, not a second one about the C++ node clang recovers with.
struct mcs { int locked; };
struct qnode { long pad; struct mcs mcs; };
struct mcs *grab(struct qnode *base, int idx) {
  return &(base + idx)->mcs; // expected-error {{is out of bounds}}
}

//--- twice.c
// The array is converted twice, as a pointer with bounds and then as a string.
#include <safec.h>
struct fname { unsigned char len, type; char name[] __counted_by(len); };
int emit(const char *n, int l);
int test(struct fname *f) {
  int r = 0;
  __unsafe { r = emit(f->name, f->len); }
  return r;
}

//--- sync.c
// Only the real builtins are refused, not a function with such a name.
static void __sync_helper(int *x) { *x = 1; }
void caller(int *x) { __sync_helper(x); }
int builtin(int *x) { return __sync_fetch_and_add(x, 1); } // expected-error {{is a compiler builtin that accesses memory without any check}}
