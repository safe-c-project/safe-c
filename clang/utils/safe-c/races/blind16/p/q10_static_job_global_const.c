#include <stdlib.h>
#define THREAD_NAME workers
#define THREAD_JOB const char *_Static
#include "thread.h"
static int work(const char *_Static *_Owned j) { free(j); return 0; }
int main(void) {
  const char *_Static *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  *j = "hi";
  struct workers w = {}; workers_spawn(&w, work, j);
  return workers_join(&w);
}
