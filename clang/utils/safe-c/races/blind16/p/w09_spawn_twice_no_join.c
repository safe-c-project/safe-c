#include <stdlib.h>
struct job { int *_Owned _Nullable p; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) { for (int n = 0; j->p && n < 100000; n++) j->p[0]++; free(_Take(j->p)); free(j); return 0; }
int main(void) {
  struct workers w = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) return 1;
    j->p = calloc(1, sizeof(int));
    workers_spawn(&w, work, j);
  }
  return workers_join(&w);
}
