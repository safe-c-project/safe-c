// why: `p` is the only pointer to this memory, so after the function returns there is no way to free it.
#include <stdlib.h>
void f(void) {
  int *_Owned _Nullable p = malloc(sizeof *p);
  if (p) *p = 1;
  free(p);
}
