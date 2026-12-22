#include <stdlib.h>
#include <stdio.h>
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex l = MUTEX_INIT;
int x _Guarded_by(l);
static void drop(void) _Releases(l) { mutex_unlock(&l); }
static int work(struct job *_Owned j) {
  void (*u)(void) = drop;
  for (int i = 0; i < 100000; i++) { mutex_lock(&l); u(); x++; mutex_lock(&l); mutex_unlock(&l); }
  free(j); return 0;
}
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
