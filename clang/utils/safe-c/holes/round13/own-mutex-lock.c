// expect: SC0047
/* the program's own pthread_mutex_lock does nothing, and mutex.h trusts it */
#include <stdlib.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
int pthread_mutex_lock(pthread_mutex_t *m) { return 0; }
int pthread_mutex_unlock(pthread_mutex_t *m) { return 0; }
struct mutex lock = MUTEX_INIT;
int hits _Guarded_by(lock);
int work(struct job *_Owned j) {
  free(j);
  for (int i = 0; i < 1000; i++) {
    mutex_lock(&lock);
    hits = !hits;
    mutex_unlock(&lock);
  }
  return 0;
}
int main(void) {
  struct workers a, b;
  struct job *_Owned _Nullable x = calloc(1, sizeof *x);
  if (!x) return 1;
  struct job *_Owned _Nullable y = calloc(1, sizeof *y);
  if (!y) { free(x); return 1; }
  workers_spawn(&a, work, x);
  workers_spawn(&b, work, y);
  return workers_join(&a) + workers_join(&b);
}
