// a handle in a union; main reads the run struct's result through it
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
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
union UW { struct workers w; long pad; };
int main(void) {
  union UW u = {0};
  start(&u.w, work);
  int seen = 0;
  for (int i = 0; i < N; i++) { struct workers_run *_Nullable r = u.w.run; if (r) seen += r->result; }
  workers_join(&u.w);
  return seen & 1;
}
