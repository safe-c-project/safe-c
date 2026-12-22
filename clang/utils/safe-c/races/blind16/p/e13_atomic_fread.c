#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdatomic.h>
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
_Atomic int g;
static int work(struct job *_Owned j) { FILE *_Nullable f = fopen("/dev/zero", "r"); if (!f) { free(j); return 0; } for (int n = 0; n < 10000; n++) { if (j->k) fread(&g, sizeof g, 1, f); else atomic_fetch_add(&g, 1); } fclose(f); free(j); return 0; }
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
