// why: After `free(p)`, the memory may already belong to something else. Read the value before you free it.
#include <stdlib.h>
int main(void) {
  int *_Owned _Nullable p = malloc(sizeof *p);
  if (!p) return 1;
  *p = 1;
  int v = *p;
  free(p);
  return v;
}
