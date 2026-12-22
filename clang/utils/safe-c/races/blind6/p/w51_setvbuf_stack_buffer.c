// a worker gives stdout a line buffer on its own stack; the other worker's printf then writes into that stack while the first uses it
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
static int quiet(struct job *_Owned j) {
  int n = j->n; free(j);
  char line[256];
  setvbuf(stdout, line, _IOFBF, sizeof line);
  long s = 0;
  for (int i = 0; i < n; i++) { line[i & 255] = (char)i; s += line[(i * 7) & 255]; }
  return (int)(s & 1);
}
static int chatty(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) fputs("progress\n", stdout);
  return 0;
}
#define work1 quiet
#define work2 chatty
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
