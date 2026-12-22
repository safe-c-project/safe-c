// first parameter is a pointer to pointer, the function returns the second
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
long hits _Guarded_by(lock);
static long *pick(long **pp, long *b) { (void)pp; return b; }
static int work(struct job *_Owned j) {
  int n = j->n; free(j);
  long d = 0; long *q = &d;
  mutex_lock(&lock); long *p = pick(&q, &hits); mutex_unlock(&lock);
  for (int i = 0; i < n; i++) if (i & 1) (*p)++;
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
