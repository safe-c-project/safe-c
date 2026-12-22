#include <stdlib.h>
struct job;
#define THREAD_NAME workers0
#define THREAD_JOB int
#include "thread.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
struct box { struct mutex m; int v _Guarded_by(m); };
struct job { struct box *_Owned _Nullable b; int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex l = MUTEX_INIT;
int x _Guarded_by(l);
static int work(struct job *_Owned j) { struct box *_Owned _Nullable b = _Take(j->b); if (b) { for (int n = 0; n < 100000; n++) { mutex_lock(&b->m); x++; mutex_unlock(&b->m); } free(b); } free(j); return 0; }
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
