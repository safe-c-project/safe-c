// data guarded by *lp(), where lp returns a different lock on each thread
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
struct mutex l1 = MUTEX_INIT;
struct mutex l2 = MUTEX_INIT;
_Thread_local int which;
static struct mutex *lp(void) { if (which) return &l1; return &l2; }
long hits _Guarded_by(*lp());
static int work1(struct job *_Owned j) {
  int n = j->n; free(j); which = 1;
  for (int i = 0; i < n; i++) { mutex_lock(lp()); hits++; mutex_unlock(lp()); }
  return 0;
}
static int work2(struct job *_Owned j) {
  int n = j->n; free(j); which = 0;
  for (int i = 0; i < n; i++) { mutex_lock(lp()); hits++; mutex_unlock(lp()); }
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
