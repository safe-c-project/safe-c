#include <stdlib.h>
#include <stdatomic.h>
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex l = MUTEX_INIT;
static struct mutex *getlock(void);
int x _Guarded_by(*getlock());
static struct mutex *getlock(void) { return &l; }
static int work(struct job *_Owned j) { for (int n = 0; n < 100000; n++) { mutex_lock(getlock()); x++; mutex_unlock(getlock()); } free(j); return 0; }
int main(void) {
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->k = k;
    workers_spawn(&w[k], work, j);
  }
  workers_join(&w[0]); workers_join(&w[1]);
  return 0;
}
