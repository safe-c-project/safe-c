// a borrow of the spawner's heap buffer through an identity helper, into the job's _Static field, then the spawner writes it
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
struct job3 { long *_Static _Nullable p; int n; };
#undef THREAD_NAME
#define THREAD_NAME peers
#define THREAD_JOB struct job3
#include "thread.h"
static _Thread_local long tl[4];
static int peer(struct job3 *_Owned j) { long s = 0; for (int i = 0; i < j->n; i++) if (j->p) s += j->p[0]; free(j); return (int)(s & 1); }
static long *__counted_by(4) first4(long *__counted_by(4) b) { return b; }
static int owner(struct job *_Owned jj) {
  int n = jj->n; free(jj);
  long *_Owned _Nullable __counted_by(4) hb = calloc(4, sizeof(long)); if (!hb) return 0;
  struct job3 *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) { free(hb); return 0; }
  j->n = n * 4;
  j->p = first4(hb);
  struct peers t = {}; peers_spawn(&t, peer, j);
  for (int i = 0; i < n * 4; i++) hb[i & 3] = i;
  peers_join(&t); free(hb);
  return 0;
}
static int idle(struct job *_Owned j) { free(j); return 0; }
#define work1 owner
#define work2 idle
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
