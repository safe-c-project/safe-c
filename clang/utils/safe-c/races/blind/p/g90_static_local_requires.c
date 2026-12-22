// main _Requires on a static local mutex guard (no caller checks main)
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
static long count _Guarded_by(lock);
static int work(struct job *_Owned j) { int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&lock); count++; mutex_unlock(&lock); } return 0; }
static void bump_all(long *p) { for (int i = 0; i < N; i++) if (i & 1) (*p)++; }
int main(void) _Requires(&lock) {
  struct workers a = {};
  start(&a, work);
  bump_all(&count);
  workers_join(&a);
  return 0;
}
