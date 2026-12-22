// two workers each lower-case the same argv string in place through an indexable view of it
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
struct job { int n; char *__null_terminated _Static s; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 20000
static int w(struct job *_Owned j) {
  int n = j->n; char *__null_terminated _Static s = j->s; free(j);
  size_t len = strlen(s);
  char *p = __null_terminated_to_indexable(s);
  for (int r = 0; r < n; r++)
    for (size_t k = 0; k < len; k++) p[k] = (char)tolower(p[k]);
  return 0;
}
static void start(struct workers *t, char *__null_terminated _Static s) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  j->s = s;
  workers_spawn(t, w, j);
}
int main(int argc, char *__null_terminated _Static const *__counted_by(argc) argv) {
  if (argc < 1) return 0;
  struct workers a = {}, b = {};
  start(&a, argv[0]);
  start(&b, argv[0]);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
