// Monte Carlo workers using drand48/srand48, whose 48-bit state is one libc global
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
static int mc(struct job *_Owned j) {
  int n = j->n; free(j);
  long in = 0;
  for (int i = 0; i < n; i++) {
    if (i % 1000 == 0) srand48(i);
    double x = drand48(), y = drand48();
    if (x * x + y * y < 1.0) in++;
  }
  return (int)(in & 1);
}
#define work1 mc
#define work2 mc
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
