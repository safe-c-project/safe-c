#include <stdlib.h>
#include <stdio.h>
_Thread_local int tl; static int *_Static g1(void) { return &tl; } int *_Static (*const gp)(void) = g1;
struct job { int *_Static _Nullable p; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) {
  int *_Nullable p = j->p;
  for (int i = 0; p && i < 100000; i++) *p += 1;
  free(j);
  return 0;
}
int main(void) {
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->p = gp();
    workers_spawn(&w[k], work, j);
  }
  workers_join(&w[0]); workers_join(&w[1]);
  return 0;
}
