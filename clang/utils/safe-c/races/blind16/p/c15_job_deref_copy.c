#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int *_Owned _Nullable p; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) {
  int *_Nullable p = j->p;
  for (int i = 0; p && i < 200000; i++) p[0] += 1;
  (void)_Take(j->p); free(j);
  return 0;
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  struct job *_Owned _Nullable k = calloc(1, sizeof *k);
  if (!k) { free(j); return 1; }
  j->p = calloc(1, sizeof(int));
  *k = *j;
  struct workers w[2] = {}; workers_spawn(&w[0], work, j); workers_spawn(&w[1], work, k);
  workers_join(&w[0]); workers_join(&w[1]);
  return 0;
}
