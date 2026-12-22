// cache lookup returns an index under the lock; the caller indexes the cache after unlocking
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
struct mutex clock_ = MUTEX_INIT;
long vals[16] _Guarded_by(clock_);
static int slot_of(int key) _Requires(clock_) { return key & 15; }
static int reader(struct job *_Owned j) {
  int n = j->n; free(j);
  long s = 0;
  for (int i = 0; i < n; i++) { mutex_lock(&clock_); int k = slot_of(i); mutex_unlock(&clock_); s += vals[k]; }
  return (int)(s & 1);
}
static int writer(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&clock_); vals[i & 15] = i; mutex_unlock(&clock_); }
  return 0;
}
#define work1 reader
#define work2 writer
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
