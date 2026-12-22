// a conditional picks &thread_local or &atomic_global for the _Static field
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
_Thread_local long mine;
_Thread_local long mine2;
struct sjob { long *_Static p; int n; };
#define THREAD_NAME sw
#define THREAD_JOB struct sjob
#include "thread.h"
static int swork(struct sjob *_Owned j) { long *p = j->p; int n = j->n; for (int i = 0; i < n; i++) if (i & 1) (*p)++; free(j); return 0; }
static int work(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  struct sjob *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  int c = rand() >= 0;
  j->p = c ? &mine : &mine2; j->n = N;
  struct sw w = {}; sw_spawn(&w, swork, j);
  for (int i = 0; i < N; i++) if (i & 1) mine++;
  sw_join(&w);
  return 0;
}
