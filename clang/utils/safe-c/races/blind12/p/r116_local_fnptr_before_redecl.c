// bump gets _Requires(lock) only on a later redeclaration; its address taken
// before that escapes the "called by name" check and runs without the lock.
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
struct mutex lock = MUTEX_INIT;
long hits _Guarded_by(lock);
long table[4] _Guarded_by(lock);
/* the well-behaved thread: always takes the lock */
static int good(struct job *_Owned j) {
  free(j);
  for (int r = 0; r < 100000; r++) { mutex_lock(&lock); hits++; table[1]++; mutex_unlock(&lock); }
  return 0;
}
static void bump(void);
static long callit(void) { void (*fp)(void) = bump; fp(); return 0; }
static void bump(void) _Requires(lock);
static void bump(void) _Requires(lock) { hits++; }
static int bad(struct job *_Owned j) {
  free(j);
  long s = 0;
  for (int r = 0; r < 100000; r++) {
s += callit();
  }
  return (int)s;
}
int main(void) {
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = mkjob(k);
    if (!j) return 1;
    if (k) workers_spawn(&w[k], bad, j); else workers_spawn(&w[k], good, j);
  }
  for (int k = 0; k < 2; k++) workers_join(&w[k]);
  return 0;
}
