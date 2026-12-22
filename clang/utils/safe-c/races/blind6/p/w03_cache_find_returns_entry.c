// cache lookup under the lock returns a pointer to the entry; the caller reads the value after unlocking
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
struct entry { int key; long val; };
struct mutex clock_ = MUTEX_INIT;
struct entry cache[16] _Guarded_by(clock_);
static struct entry *find(int key) _Requires(clock_) {
  for (int i = 0; i < 16; i++) if (cache[i].key == key) return &cache[i];
  return &cache[0];
}
static int reader(struct job *_Owned j) {
  int n = j->n; free(j);
  long s = 0;
  for (int i = 0; i < n; i++) { mutex_lock(&clock_); struct entry *e = find(i & 15); mutex_unlock(&clock_); s += e->val; }
  return (int)(s & 1);
}
static int writer(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&clock_); cache[i & 15].val = i; cache[i & 15].key = i & 15; mutex_unlock(&clock_); }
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
