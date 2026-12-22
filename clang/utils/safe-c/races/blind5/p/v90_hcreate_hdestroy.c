// two threads create and destroy the C library's one hash table (hcreate/hdestroy)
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
#include <search.h>
static int work1(struct job *_Owned j) {
  int n = j->n / 100; free(j);
  for (int i = 0; i < n; i++) { (void)hcreate(16); hdestroy(); }
  return 0;
}
#define work2 work1
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
