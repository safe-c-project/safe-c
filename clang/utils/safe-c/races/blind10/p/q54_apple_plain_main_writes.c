// main's Apple parameter in the plain 'char **apple' form: main rewrites apple[0] through a helper while a thread reads it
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
  for (int i = 0; i < n; i++) sum += s[0];
  return (int)(sum & 1);
}
static void put(char *__null_terminated p, char c) { *p = c; }
int main(int argc, char **argv, char **envp, char **apple) {
  (void)argc; (void)argv; (void)envp;
  if (!apple[0]) return 0;
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = 2000000;
  j->s = apple[0];
  struct workers a = {};
  workers_spawn(&a, w, j);
  for (int i = 0; i < 2000000; i++) put(apple[0], (i & 1) ? 'a' : 'b');
  workers_join(&a);
  return 0;
}
