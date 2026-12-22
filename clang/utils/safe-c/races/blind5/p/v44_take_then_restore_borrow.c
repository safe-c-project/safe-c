// _Take into a local, store it back, and copy the field address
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
struct buf { long *_Owned _Nullable __counted_by(n) d; size_t n; };
struct djob { struct buf b; };
#undef THREAD_NAME
#define THREAD_NAME dw
#define THREAD_JOB struct djob
#include "thread.h"
static int dwork(struct djob *_Owned j) {
  long *_Nullable d = j->b.d;
  for (int i = 0; i < N; i++) if (d && j->b.n > 0) d[0]++;
  free(_Take(j->b.d)); free(j); return 0; }
static int work1(struct job *_Owned j) { free(j); return 0; }
#define work2 work1
static void two(struct djob *_Owned j1, struct djob *_Owned j2) {
  struct dw a = {}, b = {}; dw_spawn(&a, dwork, j1); dw_spawn(&b, dwork, j2);
  dw_join(&a); dw_join(&b);
}

static int setup(void) {
  struct djob *_Owned _Nullable j1 = calloc(1, sizeof *j1);
  struct djob *_Owned _Nullable j2 = calloc(1, sizeof *j2);
  long *_Owned _Nullable d = calloc(4, sizeof(long));
  if (!j1 || !j2 || !d) { free(j1); free(j2); free(d); return 1; }
  j1->b.n = 4; j1->b.d = d;
  long *_Owned _Nullable t = _Take(j1->b.d); _Set(j1->b.d, j1->b.n, t, 4); _Set(j2->b.d, j2->b.n, j1->b.d, 4);
  two(j1, j2);
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  if (setup()) return 1;
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
