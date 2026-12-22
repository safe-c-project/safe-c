// a worker spawns a sub-worker with its own errno address in the job; both write the worker's errno
#include <stdlib.h>
#include <errno.h>
struct job { int n; int *_Static _Nullable ip; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static void set(int *p, int v) { *p = v; }
static int sub(struct job *_Owned j) {
  int n = j->n;
  int *_Static _Nullable ip = j->ip;
  free(j);
  for (int i = 0; i < n; i++) if (ip) set(ip, i);
  return 0;
}
static int top(struct job *_Owned j) {
  int n = j->n;
  free(j);
  struct job *_Owned _Nullable k = calloc(1, sizeof *k);
  if (!k) return 1;
  k->n = n;
  k->ip = &errno;
  struct workers s = {};
  workers_spawn(&s, sub, k);
  for (int i = 0; i < n; i++) errno = i & 3;
  return workers_join(&s);
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = 2000000;
  struct workers a = {};
  workers_spawn(&a, top, j);
  return workers_join(&a);
}
