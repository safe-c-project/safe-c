// recursion: a _Requires function recurses through a helper that drops the lock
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
static void down(long *p, int d) _Requires(&lock);
static void hop(long *p, int d) _Requires(&lock) {
  mutex_unlock(&lock);
  for (int i = 0; i < 200; i++) if (i & 1) (*p)++;
  mutex_lock(&lock);
  down(p, d - 1);
}
static void down(long *p, int d) _Requires(&lock) { if (d > 0) hop(p, d); }
static int work(struct job *_Owned j) {
  int n = j->n; free(j);
  mutex_lock(&lock); down(&hits, n / 200); mutex_unlock(&lock);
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
