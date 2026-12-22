#include <stdlib.h>
#include <unistd.h>
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex l = MUTEX_INIT;
int x _Guarded_by(l);
_Thread_local int tl;
static void bye(void) { tl++; }
static int work(struct job *_Owned j) { free(j); exit(0); return 0; }
int main(void) {
  atexit(bye);
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int n = 0; n < 1000000; n++) tl++;
  return workers_join(&w);
}
