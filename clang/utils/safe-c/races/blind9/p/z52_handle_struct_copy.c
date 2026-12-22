// the thread handle is copied whole; both copies joined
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
static int work(struct job *_Owned j) { free(j); return 0; }
#define work1 work
#define work2 work
static int copy_and_join(void) {
  struct workers a = {}; start(&a, work, 0);
  struct workers b = a;
  workers_join(&b);
  return workers_join(&a);
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
