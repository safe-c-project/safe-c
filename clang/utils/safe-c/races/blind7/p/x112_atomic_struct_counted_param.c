// a struct of _Atomic counters passed as a counted array of plain structs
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
struct gauge { _Atomic long v; };
struct plain { long v; };
struct gauge gs[4];
static int setter(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) atomic_store(&gs[i & 3].v, i); return 0; }
static void bump(struct plain *__counted_by(n) p, size_t n) { for (size_t k = 0; k < n; k++) p[k].v++; }
static int w(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n / 4; i++) bump((struct plain *)gs, 4); return 0; }
#define work1 setter
#define work2 w
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
