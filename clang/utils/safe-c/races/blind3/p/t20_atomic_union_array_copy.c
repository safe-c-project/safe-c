// array of unions holding a struct with an _Atomic, element copied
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
union U { struct S s; _Atomic long b; };
union U u[2];
static int work1(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) atomic_fetch_add(&u[0].s.a, 1);
  return 0;
}
static int work2(struct job *_Owned j) {
  int n = j->n; free(j); long t = 0;
  for (int i = 0; i < n; i++) { union U c = u[0]; t += atomic_load(&c.b); }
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
