// a constructor requiring two locks, one of which guards the data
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
struct mutex other = MUTEX_INIT;
[[gnu::constructor]] static void init(void) _Requires(&lock, &other) {
  struct workers w = {};
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  workers_spawn(&w, work, j);
  for (int i = 0; i < N; i++) hits++;
  workers_join(&w);
}
int main(void) { return 0; }
