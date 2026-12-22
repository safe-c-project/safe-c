// a block-scope compound literal (spawner's stack) stored into a job's _Static field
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
struct job2 { long *_Static _Nullable p; int n; };
#undef THREAD_NAME
#define THREAD_NAME peers
#define THREAD_JOB struct job2
#include "thread.h"
static int peer(struct job2 *_Owned j) { long s = 0; for (int i = 0; i < j->n; i++) if (j->p) s += j->p[0]; free(j); return (int)(s & 1); }
int main(void) {
  struct job2 *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) return 1;
  long *__counted_by(4) c = (long[4]){0};
  j->n = N; j->p = c;
  struct peers t = {}; peers_spawn(&t, peer, j);
  for (int i = 0; i < N; i++) c[0] = i;
  peers_join(&t);
  return 0;
}
