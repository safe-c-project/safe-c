// Code beside an '__unsafe { }' block in the same macro is not in the block.
// Written out or from a macro, it gets the same errors.
// RUN: %clang -fsafe-c -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s
#include <safec.h>
#include <stdlib.h>
__unsafe static int *_Nullable g;
__unsafe static void remember(int *p) { g = p; }

#define BESIDE(out) do { __unsafe { } int *_Nullable q = g; if (q) out = *q; } while (0)
#define BEFORE(out) do { int *_Nullable q = g; __unsafe { if (q) out = *q; } } while (0)
#define INSIDE(out) do { __unsafe { int *_Nullable q = g; if (q) out = *q; } } while (0)
#define NESTED(out) do { __unsafe { INSIDE(out); } int *_Nullable r = g; (void)r; } while (0)

int beside(void) { int v = 0; BESIDE(v); return v; } // expected-error {{this global is '__unsafe' and holds pointers}}
int before(void) { int v = 0; BEFORE(v); return v; } // expected-error {{this global is '__unsafe' and holds pointers}}
int nested(void) { int v = 0; NESTED(v); return v; } // expected-error {{this global is '__unsafe' and holds pointers}}
int inside(void) { int v = 0; INSIDE(v); return v; }
int written_out(void) {
  int v = 0;
  __unsafe { }
  int *_Nullable q = g; // expected-error {{this global is '__unsafe' and holds pointers}}
  if (q) v = *q;
  return v;
}

// A call in the block is in it as well, with its '_Unchecked' argument.
struct ctx { int (*_Nullable cb)(void *arg); void *_Unchecked _Nullable arg; };
int call_inside(struct ctx *c) {
  int r = 0;
  __unsafe { if (c->cb && c->arg) r = c->cb(c->arg); }
  return r;
}
