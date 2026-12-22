// THREAD_JOB is a union with a plain pointer member
#include <stdlib.h>
#include <stdatomic.h>
union ujob { long *_Nullable p; long k; };
#define THREAD_NAME workers
#define THREAD_JOB union ujob
#include "thread.h"
#define N 200000
static int work(union ujob *_Owned j) {
  long *_Nullable p = j->p;
  for (int i = 0; i < N; i++) if (p) (*p)++;
  free(j);
  return 0;
}
int main(void) {
  long *_Owned _Nullable buf = calloc(1, sizeof *buf);
  if (!buf) return 1;
  union ujob *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) { free(buf); return 1; }
  j->p = buf;
  struct workers w = {};
  workers_spawn(&w, work, j);
  for (int i = 0; i < N; i++) (*buf)++;
  workers_join(&w);
  long r = *buf; free(buf);
  return (int)(r & 1);
}
