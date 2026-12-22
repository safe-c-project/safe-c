// word counts (map, guarded): counts_get under the lock, the count bumped after unlock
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
#define MAP_NAME counts
#define MAP_VALUE long
#include "map.h"
struct mutex lock = MUTEX_INIT;
struct counts m _Guarded_by(lock);
static int writer(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) { mutex_lock(&lock); counts_put(&m, STR("a"), i); mutex_unlock(&lock); } return 0; }
static int reader(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) {
    mutex_lock(&lock);
    long *_Nullable c = counts_get(&m, STR("a"));
    mutex_unlock(&lock);
    if (c) (*c)++;
  }
  return 0;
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
