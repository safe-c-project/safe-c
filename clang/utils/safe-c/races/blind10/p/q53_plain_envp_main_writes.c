// main with plain char **envp (allowed form): envp[0] handed to a thread while main writes it
#include <stdlib.h>
struct job { int n; const char *__null_terminated _Static s; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int w(struct job *_Owned j) {
  int n = j->n;
  const char *__null_terminated _Static s = j->s;
  free(j);
  long sum = 0;
  for (int i = 0; i < n; i++) sum += *(volatile const char *)s;
  return (int)(sum & 1);
}
int main(int argc, char **argv, char **envp) {
  if (!envp[0]) return 0;
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = 2000000;
  j->s = envp[0];
  struct workers a = {};
  workers_spawn(&a, w, j);
  char *__null_terminated p = envp[0];
  for (int i = 0; i < 2000000; i++) *p = (i & 1) ? 'a' : 'b';
  workers_join(&a);
  return 0;
}
