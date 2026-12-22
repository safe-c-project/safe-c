// a static local struct of _Atomic fields copied whole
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
static long go(int add, int n) {
  static struct T { _Atomic long a; } g;
  long t = 0;
  for (int i = 0; i < n; i++) { if (add) atomic_fetch_add(&g.a, 1); else { struct T c = g; t += atomic_load(&c.a); } }
  return t;
}
static int work1(struct job *_Owned j) { int n = j->n; free(j); return (int)(go(1, n) & 1); }
static int work2(struct job *_Owned j) { int n = j->n; free(j); return (int)(go(0, n) & 1); }
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
