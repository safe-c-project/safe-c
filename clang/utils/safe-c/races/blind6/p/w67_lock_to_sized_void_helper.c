// a scrub helper taking void *__sized_by(n) is handed the global lock and zeroes it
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
static void scrub(void *__sized_by(n) p, size_t n) { memset(p, 0, n); }
static int bumper(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) { mutex_lock(&lock); hits++; mutex_unlock(&lock); } return 0; }
static int scrubber(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) { if ((i & 1023) == 0) scrub(&lock, sizeof lock); } return 0; }
#define work1 bumper
#define work2 scrubber
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
