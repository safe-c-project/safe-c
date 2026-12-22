// job field is a pointer to an owned pointer, pointing at the spawner's local owner variable
#include <stdlib.h>
#include <stdatomic.h>
struct job { long *_Nullable *_Nullable pp; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static int work(struct job *_Owned j) {
  long *_Nullable p = j->pp ? *j->pp : 0;
  for (int i = 0; i < N; i++) if (p) (*p)++;
  free(j);
  return 0;
}
int main(void) {
  long *_Owned _Nullable buf = calloc(1, sizeof *buf);
  if (!buf) return 1;
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) { free(buf); return 1; }
  { long *_Nullable lp = buf; j->pp = &lp; };
  struct workers w = {};
  workers_spawn(&w, work, j);
  for (int i = 0; i < N; i++) (*buf)++;
  workers_join(&w);
  long r = *buf; free(buf);
  return (int)(r & 1);
}
