// a static local guarded by a _Thread_local static local lock: each thread has its own lock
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
static void bump(void) {
  static _Thread_local struct mutex m = MUTEX_INIT;
  static long c _Guarded_by(m);
  mutex_lock(&m); c++; mutex_unlock(&m);
}
static int work1(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { bump(); }
  return 0;
}
static int work2(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { bump(); }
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
