#include <stdlib.h>
#include <complex.h>
#include <stdatomic.h>
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
const int tbl[4] = {1,2,3,4};
const int *_Static _Atomic gp = tbl;
static int work(struct job *_Owned j) { for (int n = 0; n < 100000; n++) { gp = gp + 0; } free(j); return 0; }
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
