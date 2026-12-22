// an _Atomic array cast and passed as an ended_by range to a summing helper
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
_Atomic long atab[4];
static int setter(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) atab[i & 3] = i; return 0; }
static long sum(const long *__ended_by(e) p, const long *e) { long t = 0; for (long k = 0; k < e - p; k++) t += p[k]; return t; }
static int w(struct job *_Owned j) { int n = j->n; free(j); long s = 0; for (int i = 0; i < n / 4; i++) s += sum((const long *)atab, (const long *)atab + 4); return (int)(s & 1); }
#define work1 setter
#define work2 w
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
