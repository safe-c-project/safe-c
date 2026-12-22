// per-thread scratch through id() into a job, spawned from a thread that is itself a spawned thread (nested spawn)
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
static int peer(struct job3 *_Owned j) { long s = 0; for (int i = 0; i < j->n; i++) if (j->p) s += j->p[0]; free(j); return (int)(s & 1); }
static _Thread_local long tl[4];
static long *id(long *p) { return p; }
#undef THREAD_NAME
#define THREAD_NAME owners
#define THREAD_JOB struct job3
#include "thread.h"
static int owner2(struct job3 *_Owned o) {
  struct job3 *_Owned _Nullable j = calloc(1, sizeof *j);
  if (j) { j->n = o->n; j->p = id(&tl[0]); for (int i = 0; i < 1000; i++) tl[0] = i; struct peers t = {}; peers_spawn(&t, peer, j); for (int i = 0; i < o->n; i++) tl[0] = i; peers_join(&t); }
  free(o);
  return 0;
}
static int w(struct job *_Owned jj) { int n = jj->n; free(jj); struct job3 *_Owned _Nullable o = calloc(1, sizeof *o); if (!o) return 0; o->n = n * 4; struct owners t = {}; owners_spawn(&t, owner2, o); return owners_join(&t); }
static int idle(struct job *_Owned j) { free(j); return 0; }
#define work1 w
#define work2 idle
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
