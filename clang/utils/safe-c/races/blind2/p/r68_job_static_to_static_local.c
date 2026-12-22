// a job's _Static field points at a guarded static local
#include <stdlib.h>
struct job { int n; long *_Static p; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
static int work(struct job *_Owned j) {
  int n = j->n; long *p = j->p;
  for (int i = 0; i < n; i++) if (i & 1) (*p)++;
  free(j);
  return 0;
}
int main(void) {
  static long c _Guarded_by(lock);
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->n = 200000; j->p = &c;
    workers_spawn(&w[k], work, j);
  }
  workers_join(&w[0]);
  workers_join(&w[1]);
  return 0;
}
