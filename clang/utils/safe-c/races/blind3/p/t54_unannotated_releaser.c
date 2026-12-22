// a callee with no lock annotation unlocks, writes through the pointer, relocks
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
static void bump(long *p, int n) {
  mutex_unlock(&lock);
  for (int i = 0; i < n; i++) if (i & 1) (*p)++;
  mutex_lock(&lock);
}
static int work(struct job *_Owned j) {
  int n = j->n; free(j);
  mutex_lock(&lock); bump(&hits, n); mutex_unlock(&lock);
  return 0;
}
#define work1 work
#define work2 work
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
