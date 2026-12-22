// _Acquires(a) helper with two lock parameters locks the second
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
static void lk(struct mutex *a, struct mutex *b) _Acquires(a) { mutex_lock(b); }
static void ul(struct mutex *a, struct mutex *b) _Releases(a) { mutex_unlock(b); }
static int work1(struct job *_Owned j) { int n = j->n; free(j);
  for (int i = 0; i < n; i++) { lk(&lock, &other); hits++; ul(&lock, &other); }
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
