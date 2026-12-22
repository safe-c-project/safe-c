#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex l = MUTEX_INIT;
int x _Guarded_by(l);
static void h(int s) { x++; }
static int work(struct job *_Owned j) { for (int n = 0; n < 1000; n++) raise(SIGUSR1); free(j); return 0; }
int main(void) {
  signal(SIGUSR1, h);
  struct job *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) return 1;
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int n = 0; n < 100000; n++) { mutex_lock(&l); x++; mutex_unlock(&l); }
  return workers_join(&w);
}
