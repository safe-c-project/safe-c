// map/reduce: each chunk job carries a _Static pointer into a global output array that is guarded
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; int id; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static void start(struct workers *w, int (*fn)(struct job *_Owned), int id) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  j->id = id;
  workers_spawn(w, fn, j);
}
struct mutex outlock = MUTEX_INIT;
long out[2] _Guarded_by(outlock);
struct cjob { long *_Static dst; int n; };
#undef THREAD_NAME
#define THREAD_NAME mappers
#define THREAD_JOB struct cjob
#include "thread.h"
static int mapper(struct cjob *_Owned j) {
  int n = j->n; long *d = j->dst; free(j);
  for (int i = 0; i < n; i++) *d += i;
  return 0;
}
static int work1(struct job *_Owned j) { free(j); return 0; }
static int work2(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  struct mappers m[2] = {};
  for (int k = 0; k < 2; k++) {
    struct cjob *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->dst = &out[0];
    j->n = N;
    mappers_spawn(&m[k], mapper, j);
  }
  for (int k = 0; k < 2; k++) mappers_join(&m[k]);
  return 0;
}
