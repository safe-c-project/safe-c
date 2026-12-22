// a guarded global owns a heap long; a borrow of the heap long outlives the unlock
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
long *_Owned _Nullable gp _Guarded_by(lock);
static int work(struct job *_Owned j) {
  int n = j->n; free(j);
  mutex_lock(&lock); long *_Nullable p = gp; mutex_unlock(&lock);
  if (p) for (int i = 0; i < n; i++) if (i & 1) (*p)++;
  return 0;
}
int main(void) {
  long *_Owned _Nullable h = calloc(1, sizeof *h);
  if (!h) return 1;
  mutex_lock(&lock); gp = h; mutex_unlock(&lock);
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  mutex_lock(&lock); free(_Take(gp)); mutex_unlock(&lock);
  return 0;
}
