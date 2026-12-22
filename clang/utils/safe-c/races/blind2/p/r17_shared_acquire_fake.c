// shared acquire/release functions with empty bodies; reader races the writer
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static void start(struct workers *w, int (*fn)(struct job *_Owned)) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  workers_spawn(w, fn, j);
}
struct mutex lock = MUTEX_INIT;
long hits _Guarded_by(lock);
[[clang::acquire_shared_capability(&lock)]] static void rl(void) { }
[[clang::release_shared_capability(&lock)]] static void ru(void) { }
static int work1(struct job *_Owned j) {
  int n = j->n; free(j); long s = 0;
  for (int i = 0; i < n; i++) { rl(); s += hits; ru(); }
  return (int)(s & 1);
}
static int work2(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&lock); hits++; mutex_unlock(&lock); }
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
