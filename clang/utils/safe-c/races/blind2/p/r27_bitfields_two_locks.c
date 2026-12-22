// adjacent bit-fields guarded by different locks share one memory location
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
struct mutex la = MUTEX_INIT;
struct mutex lb = MUTEX_INIT;
struct S { unsigned a : 4 _Guarded_by(la); unsigned b : 4 _Guarded_by(lb); };
struct S g;
static int work1(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&la); g.a++; mutex_unlock(&la); }
  return 0;
}
static int work2(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&lb); g.b++; mutex_unlock(&lb); }
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
