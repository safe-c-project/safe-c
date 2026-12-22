#include <stdlib.h>
typedef int *_Static sp;
#define THREAD_NAME workers
#define THREAD_JOB sp
#include "thread.h"
_Atomic int a;
static int work(sp *_Owned j) { free(j); return 0; }
int main(void) {
  sp *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  struct workers w = {}; workers_spawn(&w, work, j);
  return workers_join(&w);
}
