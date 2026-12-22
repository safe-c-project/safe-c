// a returned _View over an inline array of the thread's own job into a nested job's _Static field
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
struct _View span { long *__counted_by(n) p; int n; };
static struct span all(long *__counted_by(k) b, int k) { struct span s = { b, k }; return s; }
struct jo { int n; long v[4]; };
#undef THREAD_NAME
#define THREAD_NAME jos
#define THREAD_JOB struct jo
#include "thread.h"
static int owner(struct jo *_Owned jj) {
  struct job3 *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) { free(jj); return 0; }
  j->n = jj->n;
  j->p = all(jj->v, 4).p;
  struct peers t = {}; peers_spawn(&t, peer, j);
  for (int i = 0; i < jj->n; i++) jj->v[i & 3] = i;
  peers_join(&t);
  free(jj);
  return 0;
}
static int w1(struct job *_Owned j) { int n = j->n; free(j);
  struct jo *_Owned _Nullable o = calloc(1, sizeof *o); if (!o) return 0; o->n = n * 4;
  struct jos t = {}; jos_spawn(&t, owner, o); return jos_join(&t); }
static int idle(struct job *_Owned j) { free(j); return 0; }
#define work1 w1
#define work2 idle
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
