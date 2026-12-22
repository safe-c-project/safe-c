// a view with two pointer fields both from the first parameter; the second one goes to the job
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
struct _View span { long *__counted_by(n) p; int n; };
static struct span all(long *__counted_by(k) b, int k) { struct span s = { b, k }; return s; }
struct _View span2 { long *__counted_by(n) p; int n; long *__counted_by(m) q; int m; };
static struct span2 two(long *__counted_by(k) b, int k) { struct span2 s = { b, k, b, k }; return s; }
static int owner(struct job *_Owned jj) {
  int n = jj->n; free(jj);
  struct job3 *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) return 0;
  j->n = n * 4;
  j->p = two(tl, 4).q;
  struct peers t = {}; peers_spawn(&t, peer, j);
  for (int i = 0; i < n * 4; i++) tl[i & 3] = i;
  peers_join(&t);
  return 0;
}
static int idle(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  struct workers a = {}, b = {};
  start(&a, owner, 0);
  start(&b, idle, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
