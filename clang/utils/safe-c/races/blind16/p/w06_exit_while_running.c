#include <stdlib.h>
#include <stdio.h>
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) { for (int n = 0; n < 100000; n++) printf("%d\n", n); free(j); return 0; }
int main(void) {
  struct workers w[1] = {};
  struct job *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) return 1;
  workers_spawn(&w[0], work, j);
  exit(0);
}
