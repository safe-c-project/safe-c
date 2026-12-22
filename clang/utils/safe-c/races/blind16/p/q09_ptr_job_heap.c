#include <stdlib.h>
#define THREAD_NAME workers
#define THREAD_JOB int *
#include "thread.h"
static int work(int **_Owned j) { for (int n = 0; n < 100000; n++) (*j)[0]++; free(j); return 0; }
int main(void) {
  int *_Owned _Nullable c = calloc(1, sizeof(int));
  if (!c) return 1;
  int **_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) { free(c); return 1; }
  *j = c;
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int n = 0; n < 100000; n++) c[0]++;
  int r = workers_join(&w);
  free(c);
  return r;
}
