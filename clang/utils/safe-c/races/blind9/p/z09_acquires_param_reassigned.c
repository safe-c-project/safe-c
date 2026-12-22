// _Acquires(l) helper reassigns l to another lock before locking: the caller believes it holds 'lock'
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
struct mutex other = MUTEX_INIT;
long hits _Guarded_by(lock);
static void lk(struct mutex *l) _Acquires(l) { l = &other; mutex_lock(l); }
static void ul(struct mutex *l) _Releases(l) { l = &other; mutex_unlock(l); }
static int work1(struct job *_Owned j) { int n = j->n; free(j);
  for (int i = 0; i < n; i++) { lk(&lock); hits++; ul(&lock); }
  return 0; }
static int work2(struct job *_Owned j) { int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&lock); hits++; mutex_unlock(&lock); }
  return 0; }
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
