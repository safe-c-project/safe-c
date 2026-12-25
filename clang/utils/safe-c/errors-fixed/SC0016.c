// why: With `a` and `b` the same list, `move` frees the block and then reads it. Pass two different lists.
#include <stdlib.h>
struct list {
  int *_Owned _Nullable p;
};
void move(struct list *a, struct list *b) {
  free(_Take(a->p));
  a->p = _Take(b->p);
}
void f(struct list *l, struct list *other) {
  move(l, other);
}
