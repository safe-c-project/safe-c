// main's third parameter envp: an environment string handed to a thread and written by both
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; char *__null_terminated _Static s; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static int w(struct job *_Owned j) {
  int n = j->n; char *__null_terminated _Static s = j->s; free(j);
  for (int i = 0; i < n; i++) *s = (i & 1) ? 'a' : 'b';
  return 0;
}
int main(int argc, char *__null_terminated _Static const *__counted_by(argc) argv,
         char *__null_terminated _Static const *__null_terminated envp) {
  (void)argv;
  if (argc < 1 || !*envp) return 0;
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = N;
  j->s = *envp;
  struct workers t = {};
  workers_spawn(&t, w, j);
  char *__null_terminated _Static me = *envp;
  for (int i = 0; i < N; i++) *me = (i & 1) ? 'c' : 'd';
  return workers_join(&t);
}
