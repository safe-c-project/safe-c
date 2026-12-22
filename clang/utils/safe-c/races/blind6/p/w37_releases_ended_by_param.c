// flush_and_unlock takes the guarded record as a begin/end pair (__ended_by) and reads it after unlocking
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
char logbuf[16] _Guarded_by(loglock);
static long flush_and_unlock(const char *__ended_by(e) s, const char *e) _Releases(loglock) {
  mutex_unlock(&loglock);
  long t = 0;
  for (long i = 0; i < e - s; i++) t += s[i];
  return t;
}
static int worker(struct job *_Owned j) {
  int n = j->n, id = j->id; free(j);
  long acc = 0;
  for (int i = 0; i < n / 4; i++) {
    mutex_lock(&loglock);
    for (int k = 0; k < 16; k++) logbuf[k] = (char)(id + i + k);
    acc += flush_and_unlock(logbuf, logbuf + 16);
  }
  return (int)(acc & 1);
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
