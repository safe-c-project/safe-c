// the lock argument chosen by _Generic: odd iterations really take 'lb' while 'hits' is guarded by 'la'
#include <stdlib.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex la = MUTEX_INIT;
struct mutex lb = MUTEX_INIT;
long hits _Guarded_by(la);
static int w(struct job *_Owned j) {
  int n = j->n;
  free(j);
  for (int i = 0; i < n; i++) {
    if (i & 1) {
      mutex_lock(_Generic(0, int: &lb, default: &la));
      hits++;
      mutex_unlock(_Generic(0, int: &lb, default: &la));
    } else {
      mutex_lock(&la);
      hits++;
      mutex_unlock(&la);
    }
  }
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  struct job *_Owned _Nullable j1 = calloc(1, sizeof *j1);
  struct job *_Owned _Nullable j2 = calloc(1, sizeof *j2);
  if (!j1 || !j2) { free(j1); free(j2); return 1; }
  j1->n = 200000; j2->n = 200000;
  workers_spawn(&a, w, j1);
  workers_spawn(&b, w, j2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
