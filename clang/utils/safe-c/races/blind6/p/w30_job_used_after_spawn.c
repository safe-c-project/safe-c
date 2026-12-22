// main tweaks the job's count after handing it to the thread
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
static int work1(struct job *_Owned j) { int s = 0; for (int i = 0; i < j->n; i++) s += j->id; free(j); return s & 1; }
static int work2(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = N;
  struct workers w = {};
  workers_spawn(&w, work1, j);
  for (int i = 0; i < N; i++) j->id = i;
  workers_join(&w);
  return 0;
}
