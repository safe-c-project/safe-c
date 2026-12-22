// a getter locks, builds a _View over the guarded array, unlocks and returns it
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
struct _View span { long *__counted_by(n) p; int n; };
static struct mutex lock = MUTEX_INIT;
static long arr[4] _Guarded_by(lock);
static struct span snap(void) { mutex_lock(&lock); struct span s = { arr, 4 }; mutex_unlock(&lock); return s; }
static int w1(struct job *_Owned j) { int n = j->n; free(j); long s = 0; struct span v = snap();
  for (int i = 0; i < n; i++) s += v.p[i & 3]; return (int)(s & 1); }
static int w2(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) { mutex_lock(&lock); arr[i & 3] = i; mutex_unlock(&lock); } return 0; }
#define work1 w1
#define work2 w2
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
