// two functions each have a static local lock named lk guarding a global by name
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
static int work1(struct job *_Owned j);
static int work2(struct job *_Owned j);
static struct mutex lk = MUTEX_INIT;
long hits _Guarded_by(lk);
static int work1(struct job *_Owned j) { int n = j->n; free(j);
  static struct mutex lk = MUTEX_INIT;
  for (int i = 0; i < n; i++) { mutex_lock(&lk); hits++; mutex_unlock(&lk); }
  return 0; }
static int work2(struct job *_Owned j) { int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&lk); hits++; mutex_unlock(&lk); }
  return 0; }
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
