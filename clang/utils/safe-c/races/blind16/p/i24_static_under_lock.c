#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int *_Static _Nullable s; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) {
  int *_Nullable s = j->s;
  for (int i = 0; s && i < 200000; i++) s[0] += 1;
  free(j);
  return 0;
}
static int go(int *_Static _Nullable s) {
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->s = s;
    workers_spawn(&w[k], work, j);
  }
  workers_join(&w[0]); workers_join(&w[1]);
  return 0;
}
struct mutex l = MUTEX_INIT;
int gc _Guarded_by(l);
static int *_Static gp(void) _Requires(l) { return &gc; }
int main(void) { mutex_lock(&l); int *_Static p = gp(); mutex_unlock(&l); return go(p); }
