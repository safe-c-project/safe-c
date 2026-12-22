// logger formats into a guarded buffer under the lock and writes it out after unlocking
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
struct mutex loglock = MUTEX_INIT;
char logbuf[128] _Guarded_by(loglock);
static int worker(struct job *_Owned j) {
  int n = j->n, id = j->id; free(j);
  for (int i = 0; i < n / 4; i++) {
    mutex_lock(&loglock);
    snprintf(logbuf, sizeof logbuf, "worker %d step %d\n", id, i);
    mutex_unlock(&loglock);
    if (logbuf[0] == 'x') fputs("never\n", stderr);
  }
  return 0;
}
#define work1 worker
#define work2 worker
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
