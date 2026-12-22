// struct holding _Atomic copied from an array element inside an init list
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
struct S { _Atomic long a; };
struct T { long k; struct S s; };
struct S g;
struct S ga[2];
static int work(struct job *_Owned j) {
  int n = j->n; free(j); long t = 0;
  for (int i = 0; i < n; i++) { atomic_fetch_add(&g.a, 1); struct T c = { 1, ga[1] }; t += atomic_load(&c.s.a); atomic_fetch_add(&ga[1].a, 1); }
  return (int)(t & 1);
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
