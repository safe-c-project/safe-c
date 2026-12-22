// a stop flag declared volatile instead of atomic, set by one thread and polled by another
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
volatile int stop;
static int stopper(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) stop = i & 1; return 0; }
static int poller(struct job *_Owned j) { int n = j->n; free(j); long s = 0; for (int i = 0; i < n; i++) s += stop; return (int)(s & 1); }
#define work1 stopper
#define work2 poller
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
