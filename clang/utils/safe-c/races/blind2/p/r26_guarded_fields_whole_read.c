// struct whose fields are guarded; the whole struct is copied out without the lock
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
struct mutex lock = MUTEX_INIT;
struct S { long a _Guarded_by(lock); long b _Guarded_by(lock); };
struct S g;
static int work1(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&lock); g.a++; mutex_unlock(&lock); }
  return 0;
}
static long sum(struct S s) { (void)s; return 1; }
static int work2(struct job *_Owned j) {
  int n = j->n; free(j); long t = 0;
  for (int i = 0; i < n; i++) t += sum(g);
  return (int)(t & 1);
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
