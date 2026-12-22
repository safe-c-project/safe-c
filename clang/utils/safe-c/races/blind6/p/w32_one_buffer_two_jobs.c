// the same owned buffer is put into two jobs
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
struct djob { long *_Owned _Nullable __counted_by(n) data; size_t n; };
#undef THREAD_NAME
#define THREAD_NAME summers
#define THREAD_JOB struct djob
#include "thread.h"
static int summer(struct djob *_Owned j) {
  long *_Nullable d = j->data;
  for (int r = 0; r < 100; r++) for (size_t i = 0; d && i < j->n; i++) d[i] += 1;
  free(_Take(j->data)); free(j); return 0;
}
static int work1(struct job *_Owned j) { free(j); return 0; }
static int work2(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  long *_Owned _Nullable d = calloc(1000, sizeof(long));
  if (!d) return 1;
  struct djob *_Owned _Nullable a = calloc(1, sizeof *a), *_Owned _Nullable b = calloc(1, sizeof *b);
  if (!a || !b) return 1;
  a->n = 1000; a->data = d;
  b->n = 1000; b->data = d;
  struct summers s1 = {}, s2 = {};
  summers_spawn(&s1, summer, a);
  summers_spawn(&s2, summer, b);
  summers_join(&s1); summers_join(&s2);
  return 0;
}
