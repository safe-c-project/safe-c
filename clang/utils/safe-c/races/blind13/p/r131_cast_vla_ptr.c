#include <stdlib.h>
#include <string.h>
#include <unistd.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
long hits _Guarded_by(lock);
static void good(void) { mutex_lock(&lock); hits++; mutex_unlock(&lock); }

static int W(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < 300000; i++) { if (n == 0) good(); else { (void)(char (*)[hits++ % 2 + 1])0; } }
  return 0;
}
int main(void) {
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->n = k;
    workers_spawn(&w[k], W, j);
  }
  for (int k = 0; k < 2; k++) workers_join(&w[k]);
  return 0;
}
