// main declared _Requires(&lock) on a separate prior declaration; definition has no attribute
#include <stdlib.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
long hits _Guarded_by(lock);
int main(void) _Requires(&lock);
static int work(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&lock); hits++; mutex_unlock(&lock); }
  return 0;
}
int main(void) {
  struct workers w = {};
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = 200000;
  workers_spawn(&w, work, j);
  for (int i = 0; i < 200000; i++) hits++;
  workers_join(&w);
  return 0;
}
