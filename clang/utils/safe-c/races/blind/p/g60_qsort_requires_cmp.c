// qsort comparator says _Requires(&lock) and touches guarded data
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
static int cmp(const void *a, const void *b) _Requires(&lock) { hits++; return *(const int *)a - *(const int *)b; }
static int work(struct job *_Owned j) { int n = j->n; free(j);
  for (int i = 0; i < n / 100; i++) { int v[8] = {5, 3, 1, 7, 2, 8, 6, 4}; qsort(v, 8, sizeof v[0], cmp); }
  return 0; }
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
