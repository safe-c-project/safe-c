// Each thread counts in its own _Thread_local, then adds it to a guarded total.
#include <stdlib.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
_Thread_local long mine;
struct mutex lock = MUTEX_INIT;
long total _Guarded_by(lock);
static int work(struct job *_Owned j) {
  int n = j->n;
  free(j);
  for (int i = 0; i < n; i++) mine++;
  mutex_lock(&lock);
  total += mine;
  mutex_unlock(&lock);
  return 0;
}
int main(void) {
  struct workers w[4] = {};
  for (int k = 0; k < 4; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->n = 20000;
    workers_spawn(&w[k], work, j);
  }
  for (int k = 0; k < 4; k++) workers_join(&w[k]);
  mutex_lock(&lock);
  long t = total;
  mutex_unlock(&lock);
  return t == 80000 ? 0 : 1;
}
