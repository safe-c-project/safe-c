#include <stdlib.h>
struct job { size_t n; int *_Owned _Nullable __counted_by(n) p; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) { int r = (int)j->n; free(_Take(j->p)); free(j); return r; }
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  int *_Owned _Nullable d = calloc(4, sizeof(int));
  if (!d) { free(j); return 1; }
  _Set(j->p, j->n, d, 4);
  struct workers w = {}; workers_spawn(&w, work, j);
  return workers_join(&w) != 4;
}
