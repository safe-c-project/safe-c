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
  int *_Owned _Nullable a[1] = {0};
  int *_Owned _Nullable b[1] = {0};
  a[0] = calloc(1, sizeof(int));
  memcpy(b, a, sizeof a);
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->p = _Take(b[0]);
  struct workers w = {}; workers_spawn(&w, work, j);
  int *_Nullable q = a[0];
  for (int i = 0; q && i < 200000; i++) *q += 1;
  workers_join(&w);
  free(_Take(a[0]));
  return 0;
}
