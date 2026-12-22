// the writing helper is called through a function pointer
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; char *__null_terminated _Static s; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static void start(struct workers *t, int (*fn)(struct job *_Owned), char *__null_terminated _Static s) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  j->s = s;
  workers_spawn(t, fn, j);
}
static void put(char *__null_terminated p, char c) { *p = c; }
static int w(struct job *_Owned j) { int n = j->n; char *__null_terminated _Static s = j->s; free(j);
  void (*f)(char *__null_terminated, char) = put;
  for (int i = 0; i < n; i++) f(s, (i & 1) ? 'a' : 'b');
  return 0; }
int main(int argc, char *__null_terminated _Static const *__counted_by(argc) argv) {
  if (argc < 1) return 0;
  struct workers a = {}, b = {};
  start(&a, w, argv[0]);
  start(&b, w, argv[0]);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
