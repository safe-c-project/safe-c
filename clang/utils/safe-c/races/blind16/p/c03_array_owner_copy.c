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
  free(_Take(j->p)); free(j);
  return 0;
}
int main(void) {
  int *_Owned _Nullable arr[2] = {0};
  arr[0] = calloc(1, sizeof(int));
  int *_Owned _Nullable keep = arr[0];
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->p = _Take(arr[0]);
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int i = 0; keep && i < 200000; i++) keep[0] += 1;
  workers_join(&w);
  (void)_Take(keep);
  return 0;
}
