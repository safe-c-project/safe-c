// a pointer into the job passed as a vararg to a helper that keeps it in a _Static global-free way: helper writes after spawn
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
#include <stdarg.h>
struct jb { int n; long v[4]; };
#undef THREAD_NAME
#define THREAD_NAME jbs
#define THREAD_JOB struct jb
#include "thread.h"
static int rd(struct jb *_Owned j) { long s = 0; for (int i = 0; i < j->n; i++) s += j->v[0]; free(j); return (int)(s & 1); }
static long *_Static keep(int k, ...) { va_list ap; va_start(ap, k); long *_Static p = va_arg(ap, long *_Static); va_end(ap); return p; }
static int w1(struct job *_Owned jj) {
  int n = jj->n; free(jj);
  struct jb *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) return 0;
  j->n = n;
  long *_Static q = keep(1, &j->v[0]);
  struct jbs t = {}; jbs_spawn(&t, rd, j);
  for (int i = 0; i < n; i++) *q = i;
  jbs_join(&t);
  return 0;
}
static int w2(struct job *_Owned j) { free(j); return 0; }
#define work1 w1
#define work2 w2
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
