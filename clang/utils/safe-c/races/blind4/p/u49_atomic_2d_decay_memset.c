// memset of a 2-D _Atomic array, which decays to _Atomic long (*)[2]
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
_Atomic long m[2][2];
_Atomic int stop;
static int work(struct job *_Owned j) {
  int n = j->n; free(j);
  _Atomic long *__single ap = &m[0][0];
  for (int i = 0; i < n; i++) { atomic_fetch_add(ap, 1); { memset(m, 0, sizeof(long)); if (atomic_load(&stop)) break; } }
  return 0;
}
#define work1 work
#define work2 work
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
