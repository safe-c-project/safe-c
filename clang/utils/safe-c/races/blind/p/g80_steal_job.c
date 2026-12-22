// main takes the job back out of the run struct before the thread does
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
static int work(struct job *_Owned j) { int n = j->n; for (int i = 0; i < n; i++) if (i & 1) j->n++; free(j); return 0; }
int main(void) {
  struct workers a = {};
  start(&a, work);
  struct workers_run *_Nullable r = a.run;
  if (r) { struct job *_Owned _Nullable s = _Take(r->job); if (s) { for (int i = 0; i < N; i++) if (i & 1) s->n++; free(s); } }
  workers_join(&a);
  return 0;
}
