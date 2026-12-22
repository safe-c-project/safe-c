// a writable global function pointer, assigned by both threads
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
static int one(void) { return 1; }
static int two(void) { return 2; }
int (*fp)(void) = one;
static int work(struct job *_Owned j) {
  int n = j->n; free(j); int t = 0;
  for (int i = 0; i < n; i++) { if (i & 1) fp = two; else fp = one; t += fp(); }
  return t & 1;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
