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
struct cell { int *_Owned _Nullable p; };
#define VEC_NAME cells
#define VEC_TYPE struct cell
#include "vec.h"
int main(void) {
  struct cells v = {0};
  struct cell a = {0};
  a.p = calloc(1, sizeof(int));
  if (!cells_add(&v, a)) return 1;
  struct cell x = {0}, y = {0};
  cells_get(&v, 0, &x); cells_get(&v, 0, &y);
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->p = _Take(x.p);
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int i = 0; y.p && i < 200000; i++) y.p[0] += 1;
  workers_join(&w);
  (void)_Take(y.p);
  return 0;
}
