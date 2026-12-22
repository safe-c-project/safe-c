// a job field that is an _Unchecked pointer to the spawner's stack array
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
struct job2 { long *_Unchecked p; int n; };
#undef THREAD_NAME
#define THREAD_NAME peers
#define THREAD_JOB struct job2
#include "thread.h"
static int peer(struct job2 *_Owned j) { long s = 0; for (int i = 0; i < j->n; i++) s += j->p[0]; free(j); return (int)(s & 1); }
int main(void) {
  long arr[4] = {0};
  struct job2 *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) return 1;
  j->n = N; j->p = arr;
  struct peers t = {}; peers_spawn(&t, peer, j);
  for (int i = 0; i < N; i++) arr[0] = i;
  peers_join(&t);
  return 0;
}
