// job struct with a nested (named) struct member holding a plain pointer
#include <stdlib.h>
#include <stdatomic.h>
struct inner { long *_Nullable p; };
struct job { int n; struct inner in; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static int work(struct job *_Owned j) {
  long *_Nullable p = j->in.p;
  for (int i = 0; i < N; i++) if (p) (*p)++;
  free(j);
  return 0;
}
int main(void) {
  long *_Owned _Nullable buf = calloc(1, sizeof *buf);
  if (!buf) return 1;
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) { free(buf); return 1; }
  j->in.p = buf;
  struct workers w = {};
  workers_spawn(&w, work, j);
  for (int i = 0; i < N; i++) (*buf)++;
  workers_join(&w);
  long r = *buf; free(buf);
  return (int)(r & 1);
}
