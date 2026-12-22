// a counted helper clears an array of locks with memset; the global lock is passed to it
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
static void reset(struct mutex *__counted_by(n) l, size_t n) { memset(l, 0, n * sizeof *l); }
static int w(struct job *_Owned j) { int n = j->n, id = j->id; free(j); for (int i = 0; i < n; i++) { mutex_lock(&lock); hits++; mutex_unlock(&lock); if (id && (i & 1023) == 0) reset(&lock, 1); } return 0; }
#define work1 w
#define work2 w
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
