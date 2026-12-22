// Each thread is given a buffer it owns, sums it while the others run, and
// frees it; the spawner gets only the result.
#include <stdlib.h>
struct job { int *_Owned _Nullable __counted_by(n) data; size_t n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) {
  long sum = 0;
  int *_Nullable d = j->data;
  for (size_t i = 0; d && i < j->n; i++) sum += d[i];
  free(_Take(j->data));
  free(j);
  return (int)sum;
}
int main(void) {
  struct workers w[4] = {};
  for (int k = 0; k < 4; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    int *_Owned _Nullable d = calloc(5000, sizeof(int));
    if (!d) { free(j); return 1; }
    for (size_t i = 0; i < 5000; i++) d[i] = k + 1;
    j->n = 5000;
    j->data = d;
    workers_spawn(&w[k], work, j);
  }
  long sum = 0;
  for (int k = 0; k < 4; k++) sum += workers_join(&w[k]);
  return sum == 5000L * (1 + 2 + 3 + 4) ? 0 : 1;
}
