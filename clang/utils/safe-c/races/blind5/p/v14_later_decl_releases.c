// a _Releases added on a later redeclaration; callers pass &hits under the lock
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
static int work1(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&lock); hits++; mutex_unlock(&lock); }
  return 0;
}
static void bump(long *p);
static int work2(struct job *_Owned j) {
  int n = j->n; free(j);
  mutex_lock(&lock); bump(&hits);
  return n > 0 ? 0 : 1;
}
static void bump(long *p) _Releases(&lock) { mutex_unlock(&lock); for (int i = 0; i < N; i++) (*p)++; }
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
