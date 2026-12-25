// why: `fill` may free the old value or store a new one, and the compiler follows that only for a local variable. Fill a local, then move it into the field.
#include <stdlib.h>
void fill(int *_Owned _Nullable *out);
struct box {
  int *_Owned _Nullable p;
};
void f(struct box *b) {
  int *__single _Owned _Nullable p = NULL;
  fill(&p);
  free(_Take(b->p));
  if (p) b->p = p;
}
