// memcmp reads &a (pointer to array of _Atomic) while the other thread adds
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static void start(struct workers *w, int (*fn)(struct job *_Owned)) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  workers_spawn(w, fn, j);
}
_Atomic long a[2];
const long z[1];
static int work(struct job *_Owned j) {
  int n = j->n; free(j);
  _Atomic long *__single ap = &a[0];
  for (int i = 0; i < n; i++) { atomic_fetch_add(ap, 1); if (memcmp(&a, z, sizeof(long)) == 7) abort(); }
  return 0;
}
#define work1 work
#define work2 work
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
