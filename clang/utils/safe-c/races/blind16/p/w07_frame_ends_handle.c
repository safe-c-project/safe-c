#include <stdlib.h>
struct job { int *_Owned _Nullable p; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) { for (int n = 0; j->p && n < 100000; n++) j->p[0]++; free(_Take(j->p)); free(j); return 0; }
static void start(struct workers *__counted_by(1) w) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) return;
  j->p = calloc(1, sizeof(int));
  workers_spawn(&w[0], work, j);
}
int main(void) {
  struct workers w[1] = {};
  start(w);
  int big[512]; for (int i = 0; i < 512; i++) big[i] = i;
  return workers_join(&w[0]) + big[3] - 3;
}
