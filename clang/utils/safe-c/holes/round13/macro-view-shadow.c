// expect: SC0046
#include <stdlib.h>
#include "safec.h"
struct _View V { const int *_Nullable p; };
static int look(struct V v) { return v.p ? *v.p : 0; }
static void clobber(void) { volatile int a[64]; for (int i = 0; i < 64; i++) a[i] = i; }
#define BODY \
  { struct V v = {0}; r += look(v); } \
  { struct V v = {0}; { int x = 5; v.p = &x; r += look(v); } clobber(); r += look(v); }
int main(void) {
  int r = 0;
  BODY
  return r - 10;
}
