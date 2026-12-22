// config reload: reader copies the struct under the lock but rereads one field after unlocking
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
struct config { int timeout; int retries; char host[32]; };
struct mutex cfglock = MUTEX_INIT;
struct config cfg _Guarded_by(cfglock);
static int reloader(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&cfglock); cfg.timeout = i; cfg.retries = i & 3; mutex_unlock(&cfglock); }
  return 0;
}
static int reader(struct job *_Owned j) {
  int n = j->n; free(j);
  long s = 0;
  for (int i = 0; i < n; i++) {
    mutex_lock(&cfglock);
    struct config c = cfg;
    mutex_unlock(&cfglock);
    s += c.retries + (c.timeout > 5 ? cfg.timeout : 0);
  }
  return (int)(s & 1);
}
#define work1 reloader
#define work2 reader
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
