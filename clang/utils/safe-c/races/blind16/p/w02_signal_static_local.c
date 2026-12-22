#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
_Atomic int hits;
static void h(int s) { static _Thread_local int c; c++; hits++; }
static int work(struct job *_Owned j) { for (int n = 0; n < 1000; n++) raise(SIGUSR1); free(j); return 0; }
int main(void) {
  signal(SIGUSR1, h);
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) { struct job *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) return 1; workers_spawn(&w[k], work, j); }
  workers_join(&w[0]); workers_join(&w[1]);
  return 0;
}
