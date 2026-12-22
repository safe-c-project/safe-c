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
struct cell { int *_Owned _Nullable p; int pad; };
int main(void) {
  struct cell *_Owned _Nullable a = calloc(1, sizeof *a);
  if (!a) return 1;
  a->p = calloc(1, sizeof(int));
  struct cell b = {0}; b = *a;
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->p = _Take(b.p);
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int i = 0; a->p && i < 200000; i++) a->p[0] += 1;
  workers_join(&w);
  free(_Take(a->p)); free(a);
  return 0;
}
