// main's stack address travels in the job as an integer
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
#include <stdint.h>
struct ijob { uintptr_t addr; };
#define THREAD_NAME iw
#define THREAD_JOB struct ijob
#include "thread.h"
static int iwork(struct ijob *_Owned j) { long *p = (long *)j->addr; free(j); for (int i = 0; i < N; i++) if (i & 1) (*p)++; return 0; }
static int work(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  long local = 0;
  struct ijob *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->addr = (uintptr_t)&local;
  struct iw w = {}; iw_spawn(&w, iwork, j);
  for (int i = 0; i < N; i++) if (i & 1) local++;
  iw_join(&w);
  return 0;
}
