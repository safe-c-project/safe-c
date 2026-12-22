// a handle moved by assigning the struct that holds it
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
static int work(struct job *_Owned j) { int n = j->n; free(j); return n; }
struct holder { struct workers w; };
int main(void) {
  struct holder h1 = {0}, h2 = {0};
  start(&h1.w, work);
  h2 = h1;
  workers_join(&h2.w);
  return 0;
}
