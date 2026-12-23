// Undefined behavior that no run-time check caught, so the optimizer could
// drop a later bounds check, or that changed what a check itself calls.
// RUN: %clang_cc1 -fsyntax-only -fsafe-c -fbounds-safety -fnullability-safety -Wno-incompatible-pointer-types \
// RUN:   -fnullability-default=nonnull -include safec.h -triple aarch64-linux-gnu -verify -verify-ignore-unexpected=note,warning %s

// The compiler calls these: a check would go through the program's own.
void __safec_panic_at(const void *p) {} // expected-error {{the compiler calls '__safec_panic_at' itself}}
unsigned long strlen(const char *__null_terminated s) { return 500; } // expected-error {{the compiler calls 'strlen' itself}}
static int fflush(void) { return 0; } // expected-error {{the compiler calls 'fflush' itself}}
__unsafe void bzero(void *__sized_by(n) p, unsigned long n) {}
int my_strlen(int x) { return x; }

// A bool that holds 200 was an index no check looked at.
int atomics(_Atomic _Bool *b, _Atomic int *n) {
  __c11_atomic_fetch_add(b, 1, 5); // expected-error {{'b' is a bool, and this can leave a value in it that is not 0 or 1}}
  __c11_atomic_fetch_or(b, 2, 5);  // expected-error {{'b' is a bool}}
  __c11_atomic_store(b, 1, 5);
  __c11_atomic_exchange(b, 0, 5);
  return __c11_atomic_fetch_add(n, 1, 5);
}

// The same rule as for a cast, when only a warning (off here) says it.
int two(int *i, float *g, unsigned *u);
int alias(void) {
  int x = 0;
  return two(&x, &x, &x); // expected-error {{'int' and 'float' pointers to the same memory}}
}

// A block's alignment is the one asked for.
__attribute__((alloc_size(1), alloc_align(2))) __unsafe void *_Nullable _Zeroed grab(unsigned long n, unsigned long align);
__attribute__((alloc_align(1))) void *_Nullable bad_grab(unsigned long align); // expected-error {{alloc_align}}
int aligned(unsigned long a) {
  long *_Nullable p = grab(8, 1); // expected-error {{may not be aligned for 'long', which needs 8 bytes}}
  long *_Nullable q = grab(8, a); // expected-error {{may not be aligned for 'long'}}
  long *_Nullable r = grab(8, _Alignof(long));
  char *_Nullable s = grab(8, 1);
  return p == q && r && s;
}
