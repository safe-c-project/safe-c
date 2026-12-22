#include <stdlib.h>
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex l = MUTEX_INIT;
int x _Guarded_by(l);
static int work(struct job *_Owned j) { for (int n = 0; n < 1000000; n++) { mutex_lock(&l); x++; mutex_unlock(&l); } free(j); return 0; }
int main(void) {
  struct workers w[1] = {};
  struct job *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) return 1;
  workers_spawn(&w[0], work, j);
  return 0;
}
