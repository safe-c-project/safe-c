// main replaces the run struct's function pointer while the thread reads it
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
static int work(struct job *_Owned j) { int n = j->n; free(j); return n; }
static int other(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  struct workers a = {};
  start(&a, work);
  struct workers_run *_Nullable r = a.run;
  if (r) for (int i = 0; i < 1000; i++) { if (i & 1) r->fn = work; else r->fn = other; }
  workers_join(&a);
  return 0;
}
