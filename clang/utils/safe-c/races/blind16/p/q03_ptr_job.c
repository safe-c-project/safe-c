#include <stdlib.h>
#define THREAD_NAME workers
#define THREAD_JOB int *
#include "thread.h"
static int work(int **_Owned j) { for (int n = 0; n < 100000; n++) (*j)[0]++; free(j); return 0; }
int main(void) {
  int counter = 0;
  int **_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  *j = &counter;
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int n = 0; n < 100000; n++) counter++;
  return workers_join(&w);
}
