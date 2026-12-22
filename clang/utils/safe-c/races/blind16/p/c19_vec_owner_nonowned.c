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
typedef int *__single _Owned _Nullable iown;
#define VEC_NAME owns
#define VEC_TYPE iown
#include "vec.h"
int main(void) {
  struct owns v = {0};
  if (!owns_add(&v, calloc(1, sizeof(int)))) return 1;
  iown x = NULL; iown y = NULL;
  owns_get(&v, 0, &x); owns_get(&v, 0, &y);
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->p = _Take(x);
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int i = 0; y && i < 200000; i++) y[0] += 1;
  workers_join(&w);
  free(_Take(y));
  return 0;
}
