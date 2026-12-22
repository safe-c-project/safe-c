// map/reduce chunk job holds a _Static counted pointer into a guarded global output array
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
long out[4] _Guarded_by(outlock);
struct cjob { long *_Static __counted_by(cnt) dst; size_t cnt; int n; };
#undef THREAD_NAME
#define THREAD_NAME mappers
#define THREAD_JOB struct cjob
#include "thread.h"
static int mapper(struct cjob *_Owned j) {
  int n = j->n; size_t c = j->cnt; long *__counted_by(c) d = j->dst; free(j);
  for (int i = 0; i < n; i++) if (c) d[0] += i;
  return 0;
}
static int work1(struct job *_Owned j) { free(j); return 0; }
static int work2(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  struct mappers m[2] = {};
  for (int k = 0; k < 2; k++) {
    struct cjob *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->dst = out;
    j->cnt = 4;
    j->n = N;
    mappers_spawn(&m[k], mapper, j);
  }
  for (int k = 0; k < 2; k++) mappers_join(&m[k]);
  return 0;
}
