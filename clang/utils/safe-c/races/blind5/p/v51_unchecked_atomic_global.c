// an _Atomic global _Unchecked pointer published before the spawn, read back and memset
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
struct djob { long *_Owned _Nullable __counted_by(n) d; size_t n; };
#undef THREAD_NAME
#define THREAD_NAME dw
#define THREAD_JOB struct djob
#include "thread.h"
static int dwork(struct djob *_Owned j) {
  long *_Nullable d = j->d;
  for (int i = 0; i < N; i++) if (d && j->n > 0) d[0]++;
  free(_Take(j->d)); free(j); return 0; }
static int work1(struct job *_Owned j) { free(j); return 0; }
#define work2 work1
_Atomic(long *_Unchecked _Nullable) gu;
static int setup(void) {
  struct djob *_Owned _Nullable j1 = calloc(1, sizeof *j1);
  long *_Owned _Nullable d = calloc(4, sizeof(long));
  if (!j1 || !d) { free(j1); free(d); return 1; }
  gu = d;
  j1->n = 4; j1->d = d;
  struct dw a = {}; dw_spawn(&a, dwork, j1);
  for (int i = 0; i < N; i++) { long *_Unchecked _Nullable q = gu; if (q) memset(q, 0, sizeof(long)); }
  dw_join(&a);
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
