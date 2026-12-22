#include <stdlib.h>
struct job { int v; struct job *_Owned _Nullable next; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) { int r = j->v; if (j->next) free(_Take(j->next)); free(j); return r; }
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->v = 3;
  struct workers w = {}; workers_spawn(&w, work, j);
  return workers_join(&w) != 3;
}
