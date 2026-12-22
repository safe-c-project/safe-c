// stdout buffered in a global scratch array that is guarded by a lock: stdio writes it without the lock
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
char scratch[512] _Guarded_by(lock);
static int user(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&lock); scratch[i & 511] = (char)i; mutex_unlock(&lock); }
  return 0;
}
static int chatty(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) fputs("progress line\n", stdout);
  return 0;
}
#define work1 user
#define work2 chatty
int main(void) {
  mutex_lock(&lock);
  setvbuf(stdout, scratch, _IOFBF, sizeof scratch);
  mutex_unlock(&lock);
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
