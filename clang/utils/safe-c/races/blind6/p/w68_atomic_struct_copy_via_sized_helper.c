// a byte-copy helper (void *__sized_by) snapshots a struct that holds an _Atomic counter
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
struct gauge { _Atomic long v; long pad; };
struct gauge g;
static void copy_bytes(void *__sized_by(n) d, const void *__sized_by(n) s, size_t n) { memcpy(d, s, n); }
static int bumper(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) atomic_fetch_add(&g.v, 1); return 0; }
static int snap(struct job *_Owned j) { int n = j->n; free(j); long s = 0; for (int i = 0; i < n; i++) { long out[2]; copy_bytes(out, &g, sizeof out); s += out[0]; } return (int)(s & 1); }
#define work1 bumper
#define work2 snap
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
