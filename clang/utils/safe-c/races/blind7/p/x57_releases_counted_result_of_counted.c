// counted identity result passed to a counted _Releases parameter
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
struct rec { char b[32]; };
struct rec r _Guarded_by(loglock);
static long flush(const char *__counted_by(n) s, size_t n) _Releases(loglock) { mutex_unlock(&loglock); long t = 0; for (size_t i = 0; i < n; i++) t += s[i]; return t; }
static char *__counted_by(n) idc(char *__counted_by(n) p, size_t n) { return p; }
static int worker(struct job *_Owned j) {
  int n = j->n, id = j->id; free(j);
  long acc = 0;
  for (int i = 0; i < n / 4; i++) {
    mutex_lock(&loglock);
    for (int k = 0; k < 16; k++) { logbuf[k] = (char)(id + i + k); r.b[k] = (char)(id + k); }
    logbuf[20] = 0; r.b[20] = 0;
    acc += flush(idc(logbuf, 16), 16);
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
