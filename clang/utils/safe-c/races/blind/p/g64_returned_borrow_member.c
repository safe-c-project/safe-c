// a guarded struct's field address laundered through a function taking the struct
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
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
struct S { long x, y; };
struct S gs _Guarded_by(lock);
static long *pick(struct S *s) { return &s->y; }
static int work(struct job *_Owned j) { int n = j->n; free(j);
  mutex_lock(&lock); long *q = pick(&gs); mutex_unlock(&lock);
  for (int i = 0; i < n; i++) if (i & 1) (*q)++; return 0; }
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
