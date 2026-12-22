// THREAD_JOB is a plain pointer type, so the job is a long ** owning a borrow
#include <stdlib.h>
#include <stdatomic.h>

#define THREAD_NAME workers
#define THREAD_JOB long *_Nullable
#include "thread.h"
#define N 200000
static int work(long *_Nullable *_Owned j) {
  long *_Nullable p = *j;
  for (int i = 0; i < N; i++) if (p) (*p)++;
  free(j);
  return 0;
}
int main(void) {
  long *_Owned _Nullable buf = calloc(1, sizeof *buf);
  if (!buf) return 1;
  long *_Nullable *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) { free(buf); return 1; }
  *j = buf;
  struct workers w = {};
  workers_spawn(&w, work, j);
  for (int i = 0; i < N; i++) (*buf)++;
  workers_join(&w);
  long r = *buf; free(buf);
  return (int)(r & 1);
}
