// double-checked init: an atomic ready flag, then the guarded table is read without the lock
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
_Atomic int ready;
int table[256] _Guarded_by(lock);
static void init_table(void) {
  if (atomic_load(&ready)) return;
  mutex_lock(&lock);
  for (int i = 0; i < 256; i++) table[i] = i * i;
  mutex_unlock(&lock);
  atomic_store(&ready, 1);
}
static int user(struct job *_Owned j) {
  int n = j->n; free(j);
  long s = 0;
  for (int i = 0; i < n; i++) {
    init_table();
    if (atomic_load(&ready)) s += table[i & 255];
    if ((i & 1023) == 0) { mutex_lock(&lock); table[i & 255] = i; mutex_unlock(&lock); }
  }
  return (int)(s & 1);
}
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
