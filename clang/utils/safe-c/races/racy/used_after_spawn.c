// The spawner keeps using the job it gave away.
#include <stdlib.h>
struct job { long v; int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) {
  for (int i = 0; i < j->n; i++) j->v++;
  int r = (int)j->v;
  free(j);
  return r;
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  struct job *b = j;
  j->n = 100000;
  struct workers w = {};
  workers_spawn(&w, work, j);
  for (int i = 0; i < 100000; i++) b->v++;
  workers_join(&w);
  return 0;
}
