// calls through pointers to _Releases/_Acquires functions hide the unlock from the analysis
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
static void ul(void) _Releases(&lock) { mutex_unlock(&lock); }
static void lk(void) _Acquires(&lock) { mutex_lock(&lock); }
static int work(struct job *_Owned j) {
  int n = j->n; free(j);
  void (*u)(void) = ul; void (*l)(void) = lk;
  for (int i = 0; i < n; i++) { mutex_lock(&lock); u(); hits++; l(); mutex_unlock(&lock); }
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
