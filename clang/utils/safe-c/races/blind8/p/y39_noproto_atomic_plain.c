// an _Atomic global's address to a function declared without a prototype and defined with a plain long * parameter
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
static _Atomic long g;
static void bump();
static int w1(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) bump(&g); return 0; }
static void bump(long *p) { *p += 1; }
static int w2(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) atomic_fetch_add(&g, 1); return 0; }
#define work1 w1
#define work2 w2
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
