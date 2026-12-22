// a static local guarded by a _Requires parameter's lock, called with two different locks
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
struct mutex l1 = MUTEX_INIT; struct mutex l2 = MUTEX_INIT;
static void bump(struct mutex *m) _Requires(m) {
  static long c _Guarded_by(*m);
  c++;
}
static int work1(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&l1); bump(&l1); mutex_unlock(&l1); }
  return 0;
}
static int work2(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&l2); bump(&l2); mutex_unlock(&l2); }
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
