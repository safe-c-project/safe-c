#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdatomic.h>
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex l = MUTEX_INIT;
static int work(struct job *_Owned j) { static struct mutex m = MUTEX_INIT; static int c _Guarded_by(m); for (int n = 0; n < 100000; n++) { if (j->k) { mutex_lock(&m); c++; mutex_unlock(&m); } else { mutex_lock(&l); c++; mutex_unlock(&l); } } free(j); return 0; }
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
