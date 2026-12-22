// job's _Static field set to a block-scope compound literal (automatic storage)
#include <stdlib.h>
#include <stdatomic.h>
struct job { long *_Static _Nullable p; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static int work(struct job *_Owned j) {
  long *_Nullable p = j->p;
  for (int i = 0; i < N; i++) if (p) (*p)++;
  free(j);
  return 0;
}
int main(void) {
  long local = 0;
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->p = (long[1]){0};
  struct workers w = {};
  workers_spawn(&w, work, j);
  for (int i = 0; i < N; i++) local++;
  workers_join(&w);
  return (int)(local & 1);
}
