// a global '_Atomic' _Static pointer published with a TLS address through a returned _View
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
struct _View span { long *__counted_by(n) p; int n; };
static struct span all(long *__counted_by(k) b, int k) { struct span s = { b, k }; return s; }
static _Thread_local long tl[4];
static _Atomic(long *_Static _Nullable) slot;
static int w1(struct job *_Owned j) { int n = j->n; free(j); atomic_store(&slot, all(tl, 4).p);
  for (int i = 0; i < n * 4; i++) tl[i & 3] = i; return 0; }
static int w2(struct job *_Owned j) { int n = j->n; free(j); long s = 0;
  for (int i = 0; i < n * 4; i++) { long *_Static _Nullable p = atomic_load(&slot); if (p) s += p[0]; } return (int)(s & 1); }
#define work1 w1
#define work2 w2
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
