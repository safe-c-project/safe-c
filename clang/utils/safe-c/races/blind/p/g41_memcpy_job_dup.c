// memcpy of a whole job duplicates its owner; two threads own one buffer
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
struct djob { long *_Owned _Nullable __counted_by(n) d; size_t n; };
#define THREAD_NAME dw
#define THREAD_JOB struct djob
#include "thread.h"
static int dwork(struct djob *_Owned j) {
  long *_Nullable d = j->d;
  for (int i = 0; i < N; i++) if (d && j->n > 0 && (i & 1)) d[0]++;
  free(_Take(j->d)); free(j); return 0; }
static int work(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  struct djob *_Owned _Nullable j1 = calloc(1, sizeof *j1);
  struct djob *_Owned _Nullable j2 = calloc(1, sizeof *j2);
  long *_Owned _Nullable d = calloc(4, sizeof(long));
  if (!j1 || !j2 || !d) { free(j1); free(j2); free(d); return 1; }
  j1->n = 4; j1->d = d;
  memcpy(j2, j1, sizeof *j1);
  struct dw a = {}, b = {}; dw_spawn(&a, dwork, j1); dw_spawn(&b, dwork, j2);
  dw_join(&a); dw_join(&b);
  return 0;
}
