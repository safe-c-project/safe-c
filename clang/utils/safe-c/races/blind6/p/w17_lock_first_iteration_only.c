// lock taken in the first iteration only, released after the loop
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
long hits _Guarded_by(lock);
static int worker(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int r = 0; r < 4; r++) {
    for (int i = 0; i < n / 4; i++) {
      if (i == 0 && r == 0) mutex_lock(&lock);
      hits++;
    }
  }
  mutex_unlock(&lock);
  return 0;
}
#define work1 worker
#define work2 worker
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
