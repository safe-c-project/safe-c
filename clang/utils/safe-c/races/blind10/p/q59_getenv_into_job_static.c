// getenv's result kept as 'const char *_Static' in a job; main rewrites the variable's text through a helper while the thread reads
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
static void put(char *__null_terminated _Nullable p, char c) { if (p) *p = c; }
int main(void) {
  const char *__null_terminated _Static _Nullable e = getenv("PATH");
  if (!e) return 0;
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = 2000000;
  j->s = e;
  struct workers a = {};
  workers_spawn(&a, w, j);
  for (int i = 0; i < 2000000; i++) put(getenv("PATH"), (i & 1) ? '/' : '/');
  workers_join(&a);
  return 0;
}
