#include <stdlib.h>
struct _View vj { int *p; };
#define THREAD_NAME workers
#define THREAD_JOB struct vj
#include "thread.h"
static int work(struct vj *_Owned j) { for (int n = 0; n < 100000; n++) j->p[0]++; free(j); return 0; }
int main(void) {
  int counter = 0;
  struct vj *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->p = &counter;
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int n = 0; n < 100000; n++) counter++;
  return workers_join(&w);
}
