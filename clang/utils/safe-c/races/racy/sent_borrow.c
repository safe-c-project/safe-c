// A job that borrows the spawner's memory: the thread reads it while the
// spawner writes.
#include <stdlib.h>
struct job { long *p; int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) {
  long s = 0;
  for (int i = 0; i < j->n; i++) s += *j->p;
  free(j);
  return (int)s;
}
int main(void) {
  long *_Owned _Nullable x = calloc(1, sizeof *x);
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!x || !j) return 1;
  j->p = x;
  j->n = 100000;
  struct workers w = {};
  workers_spawn(&w, work, j);
  for (int i = 0; i < 100000; i++) (*x)++;
  workers_join(&w);
  free(x);
  return 0;
}
