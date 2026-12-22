// a _Static char pointer to a string literal is written (not a race: the literal is read-only memory)
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; char *__null_terminated _Static s; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int w(struct job *_Owned j) {
  char *__null_terminated _Static s = j->s; free(j);
  *s = 'x';
  return 0;
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = 1;
  j->s = "abc";
  struct workers t = {};
  workers_spawn(&t, w, j);
  return workers_join(&t);
}
