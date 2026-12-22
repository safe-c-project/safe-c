// a function returns a const borrow of its argument, given (const long *)&hits; read after unlock
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static void start(struct workers *w, int (*fn)(struct job *_Owned)) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  workers_spawn(w, fn, j);
}
struct mutex lock = MUTEX_INIT;
long hits _Guarded_by(lock);
long arr[4] _Guarded_by(lock);
struct G2 { long x, y; };
struct G2 gs _Guarded_by(lock);
static const long *cid(const long *p) { return p; }
static int work(struct job *_Owned j) {
  int n = j->n; free(j); long t = 0;
  for (int i = 0; i < n; i++) { mutex_lock(&lock); const long *q = cid((const long *)&hits); mutex_unlock(&lock); t += *q; mutex_lock(&lock); hits++; mutex_unlock(&lock); }
  return (int)(t & 1);
}
#define work1 work
#define work2 work
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
