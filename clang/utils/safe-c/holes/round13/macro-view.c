// expect: SC0046
#include <stdlib.h>
#include "safec.h"
/* two views in one macro, the second pointing at a freed-by-scope array */
struct _View S { const char *__counted_by(n) p; size_t n; };
#define TWO \
  { struct S s = {0}; r += (int)s.n; } \
  { struct S s = {0}; { char b[4] = {1, 2, 3, 4}; s.p = b, s.n = 4; } r += s.p[3]; }
int main(void) { int r = 0; TWO return r - 4; }
