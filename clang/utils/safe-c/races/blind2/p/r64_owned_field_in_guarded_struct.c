// a guarded global struct owns a heap long; a borrow of it outlives the unlock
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
struct mutex lock = MUTEX_INIT;
struct box { long *_Owned _Nullable p; };
struct box gb _Guarded_by(lock);
static int work(struct job *_Owned j) {
  int n = j->n; free(j);
  mutex_lock(&lock); long *_Nullable p = gb.p; mutex_unlock(&lock);
  if (p) for (int i = 0; i < n; i++) if (i & 1) (*p)++;
  return 0;
}
int main(void) {
  long *_Owned _Nullable h = calloc(1, sizeof *h);
  if (!h) return 1;
  mutex_lock(&lock); gb.p = h; mutex_unlock(&lock);
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  mutex_lock(&lock); free(_Take(gb.p)); mutex_unlock(&lock);
  return 0;
}
