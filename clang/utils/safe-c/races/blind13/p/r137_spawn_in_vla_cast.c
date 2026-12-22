// The move into the thread happens inside a cast to a pointer-to-VLA type.
#include <stdlib.h>
struct job { long x; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int W(struct job *_Owned j) {
  struct job *_Owned _Nullable k = j;
  for (int i = 0; i < 300000; i++) if (k) k->x++;
  (void)_Take(k);
  return 0;
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  struct workers w = {};
  (void)(char (*)[(workers_spawn(&w, W, j), 1)])0;
  for (int i = 0; i < 300000; i++) j->x++;
  workers_join(&w);
  free(j);
  return 0;
}
