// why: `run` hands its callback memory to free, but `take` only borrows it, so nobody would free it. The annotations of both have to match.
#include <stdlib.h>
void run(void (*_Nonnull fn)(int *_Owned
                             _Nullable));
static void take(int *_Owned _Nullable p) {
  free(p);
}
void f(void) {
  run(take);
}
