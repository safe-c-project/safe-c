// REQUIRES: system-darwin
// RUN: %clang -fsafe-c -O0 %s -o %t && %t

// These used to leave the pointer unset (__builtin_addressof) or crash the compiler (__builtin_launder).
static int assigned(void) { int x = 42; int *p; p = __builtin_addressof(x); return *p; }
static int initialized(void) { int x = 41; int *p = __builtin_addressof(x); return *p; }
static int laundered(void) { int x = 43; int *q = &x; int *p = __builtin_launder(q); return *p; }
int main(void) { return !(assigned() == 42 && initialized() == 41 && laundered() == 43); }
