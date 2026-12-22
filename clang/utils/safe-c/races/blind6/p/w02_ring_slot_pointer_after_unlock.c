// producer/consumer ring: the consumer takes a pointer to the slot under the lock and reads it after unlocking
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
struct mutex qlock = MUTEX_INIT;
int ring[64] _Guarded_by(qlock);
unsigned head _Guarded_by(qlock), tail _Guarded_by(qlock);
static int producer(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&qlock); ring[tail++ % 64] = i; mutex_unlock(&qlock); }
  return 0;
}
static int consumer(struct job *_Owned j) {
  int n = j->n; free(j);
  long s = 0;
  for (int i = 0; i < n; i++) {
    mutex_lock(&qlock);
    int *slot = &ring[head++ % 64];
    mutex_unlock(&qlock);
    s += *slot;
  }
  return (int)(s & 1);
}
#define work1 producer
#define work2 consumer
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
