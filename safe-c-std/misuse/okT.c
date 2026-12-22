/* Four threads, each given a job it owns and frees; a counter they share under a lock. */
#include <stdio.h>
#include <stdlib.h>
struct job { int *_Owned _Nullable __counted_by(n) data; size_t n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"

struct mutex lock = MUTEX_INIT;
long total _Guarded_by(lock);

static int work(struct job *_Owned j) {
  long sum = 0;
  int *_Nullable d = j->data;
  for (size_t i = 0; d && i < j->n; i++)
    sum += d[i];
  mutex_lock(&lock);
  total += sum;
  mutex_unlock(&lock);
  free(_Take(j->data));
  free(j);
  return (int)sum;
}

int main(void) {
  struct workers w[4] = {};
  for (int k = 0; k < 4; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    int *_Owned _Nullable d = calloc(100, sizeof(int));
    if (!d) { free(j); return 1; }
    for (size_t i = 0; i < 100; i++) d[i] = k;
    j->n = 100;
    j->data = d;
    workers_spawn(&w[k], work, j);
  }
  int sum = 0;
  for (int k = 0; k < 4; k++) sum += workers_join(&w[k]);
  mutex_lock(&lock);
  long t = total;
  mutex_unlock(&lock);
  printf("%d %ld\n", sum, t);
  return !(sum == 600 && t == 600);
}
