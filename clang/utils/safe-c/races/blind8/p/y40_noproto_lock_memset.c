// a lock's address to an unprototyped function that clears it as a long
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
static struct mutex lock = MUTEX_INIT;
static long hits _Guarded_by(lock);
static void clear();
static int w1(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) clear(&lock); return 0; }
static void clear(long *p) { *p = 0; }
static int w2(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) { mutex_lock(&lock); hits++; mutex_unlock(&lock); } return 0; }
#define work1 w1
#define work2 w2
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
