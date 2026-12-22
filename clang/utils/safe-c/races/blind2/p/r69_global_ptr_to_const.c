// a global 'const char *' (the pointer itself is not const), assigned by both threads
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
const char *g = "a";
static int work(struct job *_Owned j) {
  int n = j->n; free(j); int t = 0;
  for (int i = 0; i < n; i++) { if (i & 1) g = "b"; t += g[0]; }
  return t & 1;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
