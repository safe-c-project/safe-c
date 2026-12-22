// a static local lock reassigned while held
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
static int work(struct job *_Owned j) {
  static struct mutex m = MUTEX_INIT;
  static long c _Guarded_by(m);
  int n = j->n; free(j);
  struct mutex z = MUTEX_INIT;
  for (int i = 0; i < n; i++) { mutex_lock(&m); m = z; c++; mutex_unlock(&m); }
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
