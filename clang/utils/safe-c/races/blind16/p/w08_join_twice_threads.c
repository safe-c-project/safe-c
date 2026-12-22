#include <stdlib.h>
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) { int k = j->k; free(j); return k; }
int main(void) {
  struct workers w = {};
  struct job *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) return 1;
  j->k = 4;
  workers_spawn(&w, work, j);
  int a = workers_join(&w);
  int b = workers_join(&w);
  return a + b - 8;
}
