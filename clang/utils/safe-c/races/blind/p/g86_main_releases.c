// main is _Releases(&lock): it may assume it holds the lock at entry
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
struct mutex lock = MUTEX_INIT;
long hits _Guarded_by(lock);
static int work(struct job *_Owned j) { int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&lock); hits++; mutex_unlock(&lock); } return 0; }
int main(void) _Releases(&lock) {
  struct workers a = {};
  start(&a, work);
  for (int i = 0; i < N; i++) if (i & 1) hits++;
  workers_join(&a);
  mutex_unlock(&lock);
  return 0;
}
