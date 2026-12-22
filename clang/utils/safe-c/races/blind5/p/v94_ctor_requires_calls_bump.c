// a _Requires constructor calls a _Requires helper: the helper is checked, the constructor's lock is never taken
#include <stdatomic.h>
#include <stdlib.h>
#include <stdio.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
struct mutex lock = MUTEX_INIT;
long hits _Guarded_by(lock);
static int work(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&lock); hits++; mutex_unlock(&lock); }
  return 0;
}
static void bump(void) _Requires(&lock) { hits++; }
[[gnu::constructor]] static void init(void) _Requires(&lock) {
  struct workers w = {};
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  workers_spawn(&w, work, j);
  for (int i = 0; i < N; i++) bump();
  workers_join(&w);
}
int main(void) { return 0; }
