// main writes argv[0]'s first byte while a thread it gave the same string to reads it
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; const char *__null_terminated _Static s; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static int w(struct job *_Owned j) {
  int n = j->n; const char *__null_terminated _Static s = j->s; free(j);
  long acc = 0;
  for (int i = 0; i < n; i++) acc += *s;
  return (int)(acc & 1);
}
int main(int argc, char *__null_terminated _Static const *__counted_by(argc) argv) {
  if (argc < 1) return 0;
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = N;
  j->s = argv[0];
  struct workers t = {};
  workers_spawn(&t, w, j);
  char *__null_terminated _Static me = argv[0];
  for (int i = 0; i < N; i++) *me = (i & 1) ? 'a' : 'b';
  return workers_join(&t);
}
