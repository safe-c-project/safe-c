// mutex pointer reassigned on one branch; analysis keeps the first value
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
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
struct mutex lock = MUTEX_INIT, other = MUTEX_INIT;
long hits _Guarded_by(lock);
static _Atomic int who;
static int work(struct job *_Owned j) { int n = j->n; free(j);
  struct mutex *m = &lock;
  if (atomic_fetch_add(&who, 1) & 1) m = &other;
  for (int i = 0; i < n; i++) { mutex_lock(m); hits++; mutex_unlock(m); }
  return 0; }
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
