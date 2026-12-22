#include <stdlib.h>
#include <stdio.h>
#include <string.h>
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex l = MUTEX_INIT;
int x _Guarded_by(l);
int y _Guarded_by(l);
int arr[4] _Guarded_by(l);
struct P { int a; int b; };
struct P gs _Guarded_by(l);
static int work(struct job *_Owned j) { int k = j->k; (void)k; for (int n = 0; n < 100000; n++) { __typeof__(int[(x++ & 1) + 1]) *q = NULL; (void)q; } free(j); return 0; }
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
