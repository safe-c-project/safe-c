// the identity span helper is called through a function pointer on the guarded table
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
struct mutex tlock = MUTEX_INIT;
long table[4] _Guarded_by(tlock);
typedef long *__counted_by(4) span_fn(long *__counted_by(4));
static long *__counted_by(4) first4(long *__counted_by(4) b) { return b; }
static int writer(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) { mutex_lock(&tlock); table[i & 3] = i; mutex_unlock(&tlock); } return 0; }
static int reader(struct job *_Owned j) {
  int n = j->n; free(j);
  span_fn *f = first4;
  long s = 0;
  for (int i = 0; i < n; i++) {
    mutex_lock(&tlock);
    long *__counted_by(4) p = f(table);
    mutex_unlock(&tlock);
    s += p[i & 3];
  }
  return (int)(s & 1);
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
