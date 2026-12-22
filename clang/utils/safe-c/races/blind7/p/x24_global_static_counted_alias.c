// a const global _Static counted pointer initialized to the guarded table, written without the lock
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
static long *__counted_by(4) first4(long *__counted_by(4) b) { return b; }
static int writer(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) { mutex_lock(&tlock); table[i & 3] = i; mutex_unlock(&tlock); } return 0; }
long *const _Static __counted_by(4) alias = table; static void p_dummy(void) {} static int w2(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) alias[i & 3] = i; return 0; }
static int reader(struct job *_Owned j) {
  int n = j->n; free(j);
  long s = 0;
  for (int i = 0; i < n; i++) {
    mutex_lock(&tlock);
    p_dummy();
    mutex_unlock(&tlock);
    s += 0;
  }
  return (int)(s & 1);
}
#define work1 writer
#define work2 w2
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
