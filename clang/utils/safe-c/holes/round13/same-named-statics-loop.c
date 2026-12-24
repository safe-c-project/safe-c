// expect: SC0025
/* a guarded static local whose name repeats is used after its lock is given back */
#include <stdlib.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
static void fill(int *__counted_by(2) p, int v) { p[0] += v; }
int work(struct job *_Owned j) {
  free(j);
  { static int x[2] _Guarded_by(lock); mutex_lock(&lock); x[0]++; mutex_unlock(&lock); }
  for (int i = 0; i < 1000; i++) {
    static int x[2] _Guarded_by(lock);
    mutex_lock(&lock);
    fill(x, (mutex_unlock(&lock), 1));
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
