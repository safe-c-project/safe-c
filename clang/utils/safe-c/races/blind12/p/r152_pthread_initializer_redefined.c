// PTHREAD_MUTEX_INITIALIZER is redefined to an invalid signature, so the lock
// spelled MUTEX_INIT is never a valid mutex and excludes nobody.
#include <stdlib.h>
#include <stddef.h>
#include <unistd.h>
#include <stdatomic.h>
#include <string.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static struct job *_Owned _Nullable mkjob(int n) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (j) j->n = n;
  return j;
}
#undef PTHREAD_MUTEX_INITIALIZER
#define PTHREAD_MUTEX_INITIALIZER {0, {0}}
struct mutex lock = MUTEX_INIT;
long hits _Guarded_by(lock);
long table[4] _Guarded_by(lock);
/* the well-behaved thread: always takes the lock */
static int good(struct job *_Owned j) {
  free(j);
  for (int r = 0; r < 100000; r++) { mutex_lock(&lock); hits++; table[1]++; mutex_unlock(&lock); }
  return 0;
}

static int bad(struct job *_Owned j) {
  free(j);
  long s = 0;
  for (int r = 0; r < 100000; r++) {
mutex_lock(&lock); hits++; mutex_unlock(&lock);
  }
  return (int)s;
}
int main(void) {
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = mkjob(k);
    if (!j) return 1;
    if (k) workers_spawn(&w[k], bad, j); else workers_spawn(&w[k], bad, j);
  }
  for (int k = 0; k < 2; k++) workers_join(&w[k]);
  return 0;
}
