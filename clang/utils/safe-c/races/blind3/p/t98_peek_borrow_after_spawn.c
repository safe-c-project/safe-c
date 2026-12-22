// a borrow of the job's buffer, returned by a function, used after the job moves

#include <stdlib.h>
struct job { int n; long *_Owned _Nullable data; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) {
  int n = j->n; long *_Nullable d = j->data;
  for (int i = 0; i < n; i++) if (d) d[0]++;
  free(_Take(j->data)); free(j);
  return 0;
}
static long *_Nullable peek(struct job *q) { return q->data; }
int main(void) {
  struct workers w = {};
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  long *_Owned _Nullable d = calloc(1, sizeof(long));
  if (!d) { free(j); return 1; }
  j->n = 200000; j->data = d;
  long *_Nullable b = peek(j);
  workers_spawn(&w, work, j);
  for (int i = 0; i < 200000; i++) { if (b) b[0]++; }
  workers_join(&w);
  return 0;
}
