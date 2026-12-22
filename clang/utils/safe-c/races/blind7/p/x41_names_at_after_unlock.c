// name registry (owned strings vec, guarded): names_at borrow read after unlock while another thread replaces entries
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
#define VEC_NAME names
#define VEC_TYPE char *_Owned _Nullable __null_terminated
#define VEC_BORROW char *_Nullable __null_terminated
#define VEC_OWNED 1
#include "vec.h"
struct mutex lock = MUTEX_INIT;
struct names reg _Guarded_by(lock);
static int writer(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) { mutex_lock(&lock); char *_Owned _Nullable __null_terminated x = names_pop(&reg); free(x); char *_Owned _Nullable __null_terminated d = strdup("worker"); if (d) names_add(&reg, d); mutex_unlock(&lock); } return 0; }
static int reader(struct job *_Owned j) {
  int n = j->n; free(j); long s = 0;
  for (int i = 0; i < n; i++) {
    mutex_lock(&lock);
    char *_Nullable __null_terminated nm = names_at(&reg, 0);
    mutex_unlock(&lock);
    if (nm) s += nm[0];
  }
  return (int)(s & 1);
}
#define work1 writer
#define work2 reader
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
