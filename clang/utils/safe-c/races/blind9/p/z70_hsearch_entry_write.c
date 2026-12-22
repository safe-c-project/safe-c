// hsearch's process-wide table: both threads find the same entry and write its data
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
#include <search.h>
static int work(struct job *_Owned j) { int n = j->n; free(j);
  char key[2] = "k"; ENTRY e = { key, NULL };
  for (int i = 0; i < n; i++) { ENTRY *_Nullable r = hsearch(e, FIND); if (r) r->data = NULL; }
  return 0; }
#define work1 work
#define work2 work
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
