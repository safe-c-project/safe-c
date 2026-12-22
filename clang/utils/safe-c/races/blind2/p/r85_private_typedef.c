// a typedef of the handle and of the run struct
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
typedef struct workers W;
typedef struct workers_run R;
int main(void) {
  W a = {};
  start(&a, work);
  int seen = 0;
  for (int i = 0; i < N; i++) { R *_Nullable r = a.run; if (r) seen += r->result; }
  workers_join(&a);
  return seen & 1;
}
