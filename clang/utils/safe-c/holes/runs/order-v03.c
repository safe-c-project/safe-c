#include <stdlib.h>
#include "safec.h"
/* side effect twice: i++ steps twice, no owner in sight */
static const int tbl[4] = {1, 2, 3, 4};
struct cur { const int *_Static __bidi_indexable p; };
int main(void) {
  struct cur c[4] = {0}; for (int k = 0; k < 4; k++) c[k].p = tbl;
  int i = 0;
  c[i++].p++;
  return i - 1;
}
