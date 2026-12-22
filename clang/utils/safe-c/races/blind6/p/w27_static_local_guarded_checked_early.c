// lazy init: a guarded static local tested before taking the lock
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
struct mutex lock = MUTEX_INIT;
static long get_base(void) {
  static long base _Guarded_by(lock);
  if (base) return base;
  mutex_lock(&lock); base = 42; long b = base; mutex_unlock(&lock);
  return b;
}
static int user(struct job *_Owned j) { int n = j->n; free(j); long s = 0; for (int i = 0; i < n; i++) s += get_base(); return (int)(s & 1); }
#define work1 user
#define work2 user
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
