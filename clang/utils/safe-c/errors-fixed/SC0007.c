// why: After the copy, `a->p` and `b->p` would point to the same block, and both would free it. Move the pointer instead: `_Take` leaves null behind.
#include <stdlib.h>
struct box {
  int *_Owned _Nullable p;
};
void f(struct box *a, struct box *b) {
  int *_Owned _Nullable moved = _Take(b->p);
  free(_Take(a->p));
  a->p = moved;
}
