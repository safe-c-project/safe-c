// line-length counting with mblen in two threads; mblen keeps one shift state for the program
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
static int count(struct job *_Owned j) {
  int n = j->n; free(j);
  long c = 0;
  for (int i = 0; i < n; i++) { mblen(NULL, 0); c += mblen("xy", 2); }
  return (int)(c & 1);
}
#define work1 count
#define work2 count
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
