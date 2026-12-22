// producer takes a span from a helper returning a counted borrow of the job, spawns, writes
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
struct job2 { size_t n; char *_Owned _Nullable __counted_by(n) buf; };
#undef THREAD_NAME
#define THREAD_NAME bufw
#define THREAD_JOB struct job2
#include "thread.h"
static int consume(struct job2 *_Owned j) { long s = 0; for (int r = 0; r < 20000; r++) if (j->buf) for (size_t k = 0; k < j->n; k++) s += j->buf[k]; free(j->buf); free(j); return (int)(s & 1); }
static struct job2 *_Owned _Nullable mkjob(void) { struct job2 *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) return NULL; char *_Owned _Nullable __counted_by(64) b = calloc(64, 1); if (!b) { free(j); return NULL; } j->buf = b; j->n = 64; return j; }
static char *_Nullable __counted_by_or_null(64) span(struct job2 *j) { if (!j->buf || j->n < 64) return NULL; return j->buf; }
static int w1(struct job *_Owned j) { free(j); return 0; }
static int w2(struct job *_Owned jj) {
  free(jj);
  struct job2 *_Owned _Nullable j = mkjob(); if (!j) return 0;
  char *_Nullable __counted_by_or_null(64) s = span(j); struct bufw t = {}; bufw_spawn(&t, consume, j); for (int r = 0; r < 20000; r++) if (s) s[r & 63] = (char)r; bufw_join(&t);
  return 0;
}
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
