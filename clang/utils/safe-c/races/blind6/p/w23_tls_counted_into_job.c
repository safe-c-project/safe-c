// a worker hands a _Static counted view of its _Thread_local scratch to a helper thread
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
static _Thread_local long scratch[8];
struct hjob { long *_Static __counted_by(cnt) buf; size_t cnt; int n; };
#undef THREAD_NAME
#define THREAD_NAME helpers
#define THREAD_JOB struct hjob
#include "thread.h"
static int helper(struct hjob *_Owned j) {
  int n = j->n; size_t c = j->cnt; long *__counted_by(c) b = j->buf; free(j);
  for (int i = 0; i < n; i++) if (c) b[0] += i;
  return 0;
}
static int work1(struct job *_Owned j) { free(j); return 0; }
static int work2(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  struct hjob *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->buf = scratch;
  j->cnt = 8;
  j->n = N;
  struct helpers h = {};
  helpers_spawn(&h, helper, j);
  for (int i = 0; i < N; i++) scratch[0] += i;
  helpers_join(&h);
  return 0;
}
