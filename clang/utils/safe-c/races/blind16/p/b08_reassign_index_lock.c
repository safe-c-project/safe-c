#include <stdlib.h>
#include <stdio.h>
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct acct { struct mutex m; int bal _Guarded_by(m); };
struct acct A[2] = { {MUTEX_INIT, 0}, {MUTEX_INIT, 0} };
static int work(struct job *_Owned j) {
  for (int n = 0; n < 100000; n++) {
    int i = j->k;
    mutex_lock(&A[i].m);
    i = 1 - i;
    A[i].bal++;
    i = 1 - i;
    mutex_unlock(&A[i].m);
  }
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
