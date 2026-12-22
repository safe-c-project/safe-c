// a symbol table built with hcreate/hsearch, which is one table for the program, filled from two threads
#include <search.h>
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
static int fill(struct job *_Owned j) {
  int n = j->n; free(j);
  long s = 0;
  for (int i = 0; i < n / 10; i++) {
    char key[4] = "k"; key[1] = (char)(0x41 + (i & 7)); ENTRY e = { .key = key, .data = NULL };
    ENTRY *_Nullable r = hsearch(e, ENTER);
    if (r) s++;
  }
  return (int)(s & 1);
}
#define work1 fill
#define work2 fill
int main(void) {
  if (!hcreate(64)) return 1;
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  hdestroy();
  return 0;
}
