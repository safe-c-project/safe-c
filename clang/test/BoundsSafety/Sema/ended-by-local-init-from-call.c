// RUN: %clang_cc1 -fsyntax-only -fbounds-safety -verify %s
// RUN: %clang_cc1 -emit-llvm -o /dev/null -fbounds-safety %s

// An __ended_by local initialized from a call (a pointer with side effects)
// used to hit an assertion in the bounds check builder. The call is
// materialized once, as for __counted_by.

// expected-no-diagnostics

#include <ptrcheck.h>
#include <stdint.h>

typedef struct { const uint8_t *__ended_by(end) ptr; const uint8_t *end; } RC;
static inline const uint8_t *__bidi_indexable rc_ptr(RC *rc) { return rc->ptr; }
static inline const uint8_t *rc_end(RC *rc) { return rc->end; }
int dec(const uint8_t *__ended_by(end) *src, const uint8_t *end);

int pop(RC *rc) {
  const uint8_t *__bidi_indexable const start = rc_ptr(rc);
  const uint8_t *end = rc_end(rc);
  const uint8_t *__ended_by(end) ptr = start;
  int r = dec(&ptr, end);
  return r + (int)(ptr - start);
}
