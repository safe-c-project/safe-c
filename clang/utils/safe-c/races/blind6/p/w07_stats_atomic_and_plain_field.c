// request stats: request count is atomic, byte count beside it is plain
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
struct stats { _Atomic long requests; long bytes; };
struct stats st;
static int handle(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { atomic_fetch_add(&st.requests, 1); st.bytes += 100; }
  return 0;
}
#define work1 handle
#define work2 handle
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
