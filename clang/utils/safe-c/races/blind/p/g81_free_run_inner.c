// main empties and frees the run struct while the thread still runs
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
static int work(struct job *_Owned j) { int n = j->n; free(j); long s = 0; for (int i = 0; i < n * 10; i++) s += i; return (int)s; }
int main(void) {
  struct workers a = {};
  start(&a, work);
  struct workers_run *_Owned _Nullable r = _Take(a.run);
  if (r) { free(_Take(r->job)); free(r); }
  workers_join(&a);
  return 0;
}
