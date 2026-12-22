#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { char *_Static _Nullable s; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) {
  char *_Nullable s = j->s;
  for (int i = 0; s && i < 200000; i++) s[0] = (char)(s[0] | 1);
  free(j);
  return 0;
}
static int go(char *_Static _Nullable s) {
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->s = s;
    workers_spawn(&w[k], work, j);
  }
  workers_join(&w[0]); workers_join(&w[1]);
  return 0;
}
int main(int argc, const char *__null_terminated _Static const *__counted_by(argc) argv, char *__null_terminated _Static *__null_terminated envp) {
  (void)argv; return go(envp[0]); }
