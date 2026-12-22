// an _Atomic global owner; threads load borrows out of it
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static void start(struct workers *w, int (*fn)(struct job *_Owned)) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  workers_spawn(w, fn, j);
}
_Atomic(long *_Owned _Nullable) gp;
static int work(struct job *_Owned j) {
  int n = j->n; free(j);
  long *_Nullable p = atomic_load(&gp);
  if (p) for (int i = 0; i < n; i++) if (i & 1) (*p)++;
  return 0;
}
int main(void) {
  long *_Owned _Nullable h = calloc(1, sizeof *h);
  if (!h) return 1;
  atomic_store(&gp, h);
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  free(atomic_exchange(&gp, NULL));
  return 0;
}
