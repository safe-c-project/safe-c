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
  int *_Owned _Nullable d = calloc(1, sizeof(int));
  if (!d) return 1;
  struct job tmp = { .p = d };
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) { free(_Take(tmp.p)); return 1; }
  j->p = _Take(tmp.p);
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int i = 0; i < 200000; i++) d[0] += 1;
  workers_join(&w);
  free(d);
  return 0;
}
