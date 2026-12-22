// a thread publishes its own errno address in a guarded global; main takes it under the lock and writes the thread's errno after unlocking
#include <stdlib.h>
#include <errno.h>
#include <stdatomic.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
int *_Static _Nullable slot _Guarded_by(lock);
_Atomic int ready;
static int w(struct job *_Owned j) {
  int n = j->n;
  free(j);
  mutex_lock(&lock);
  slot = &errno;
  mutex_unlock(&lock);
  atomic_store(&ready, 1);
  long sum = 0;
  for (int i = 0; i < n; i++) { errno = i & 3; sum += errno; }
  return (int)(sum & 1);
}
static void set(int *p, int v) { *p = v; }
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = 2000000;
  struct workers a = {};
  workers_spawn(&a, w, j);
  while (!atomic_load(&ready)) {}
  mutex_lock(&lock);
  int *_Static _Nullable p = slot;
  mutex_unlock(&lock);
  for (int i = 0; i < 2000000; i++) if (p) set(p, 9);
  workers_join(&a);
  return 0;
}
