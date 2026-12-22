// one thread rewrites an env var while another reads the getenv string
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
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
static _Atomic int who;
static int work(struct job *_Owned j) { int n = j->n; free(j); long s = 0;
  int me = atomic_fetch_add(&who, 1) & 1;
  for (int i = 0; i < n / 10; i++) {
    if (me) setenv("SAFEC_X", (i & 1) ? "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa" : "b", 1);
    else { const char *_Nullable e = getenv("SAFEC_X"); if (e) s += e[0]; }
  }
  return (int)(s & 1); }
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
