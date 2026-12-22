// per-thread stats in _Thread_local, registered by address in a global table so a monitor can sum them
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; int id; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static void start(struct workers *w, int (*fn)(struct job *_Owned), int id) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  j->id = id;
  workers_spawn(w, fn, j);
}
struct mutex reglock = MUTEX_INIT;
_Thread_local long my_hits;
long *_Nullable registry[2] _Guarded_by(reglock);
static int worker(struct job *_Owned j) {
  int n = j->n, id = j->id; free(j);
  mutex_lock(&reglock); registry[id] = &my_hits; mutex_unlock(&reglock);
  for (int i = 0; i < n; i++) {
    my_hits++;
    mutex_lock(&reglock);
    long *_Nullable other = registry[1 - id];
    long v = other ? *other : 0;
    mutex_unlock(&reglock);
    (void)v;
  }
  return 0;
}
#define work1 worker
#define work2 worker
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
