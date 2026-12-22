// result cache (vec, guarded): ints_at under the lock, element read after unlock while the writer grows it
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
#define VEC_NAME ints
#define VEC_TYPE long
#include "vec.h"
struct mutex lock = MUTEX_INIT;
struct ints cache _Guarded_by(lock);
static int writer(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) { mutex_lock(&lock); if (cache.len > 1000) cache.len = 0; ints_add(&cache, i); mutex_unlock(&lock); } return 0; }
static int reader(struct job *_Owned j) {
  int n = j->n; free(j); long s = 0;
  for (int i = 0; i < n; i++) {
    mutex_lock(&lock);
    long *_Nullable p = ints_at(&cache, 0);
    mutex_unlock(&lock);
    if (p) s += *p;
  }
  return (int)(s & 1);
}
#define work1 writer
#define work2 reader
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
