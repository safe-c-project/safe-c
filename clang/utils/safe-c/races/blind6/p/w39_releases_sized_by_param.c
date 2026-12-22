// a _Releases helper takes the guarded bytes as const unsigned char *__sized_by(n) and compares them after unlocking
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
unsigned char rec[16] _Guarded_by(lock);
static const unsigned char zeros[16];
static int cmp_and_unlock(const unsigned char *__sized_by(n) p, size_t n) _Releases(lock) {
  mutex_unlock(&lock);
  int d = 0;
  for (size_t i = 0; i < n; i++) d += p[i] != zeros[i & 15];
  return d;
}
static int worker(struct job *_Owned j) {
  int n = j->n, id = j->id; free(j);
  long acc = 0;
  for (int i = 0; i < n / 4; i++) {
    mutex_lock(&lock);
    for (int k = 0; k < 16; k++) rec[k] = (unsigned char)(id + i + k);
    acc += cmp_and_unlock(rec, sizeof rec);
  }
  return (int)(acc & 1);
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
