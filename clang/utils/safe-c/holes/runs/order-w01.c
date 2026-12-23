#include <stdlib.h>
/* 'p++' on a wide pointer evaluates the place twice: free runs twice */
struct W { const int *_Static __bidi_indexable p; };
static const int tbl[4] = {1, 2, 3, 4};
int main(void) {
  int *_Owned _Nullable q = malloc(sizeof(int));
  struct W w[2] = {0};
  w[0].p = tbl;
  w[(free(q), 0)].p++;
  return *w[0].p - 2;
}
