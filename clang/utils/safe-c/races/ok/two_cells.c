// One lock guards two counters that must stay equal; a reader checks them.
#include <stdlib.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
long a _Guarded_by(lock);
long b _Guarded_by(lock);
static int bump(struct job *_Owned j) {
  int n = j->n;
  free(j);
  for (int i = 0; i < n; i++) {
    mutex_lock(&lock);
    a++;
    b++;
    mutex_unlock(&lock);
  }
  return 0;
}
static int look(struct job *_Owned j) {
  int n = j->n, bad = 0;
  free(j);
  for (int i = 0; i < n; i++) {
    mutex_lock(&lock);
    bad |= a != b;
    mutex_unlock(&lock);
  }
  return bad;
}
int main(void) {
  struct workers w[3] = {};
  for (int k = 0; k < 3; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->n = 20000;
    if (k == 2) workers_spawn(&w[k], look, j);
    else workers_spawn(&w[k], bump, j);
  }
  int bad = 0;
  for (int k = 0; k < 3; k++) bad |= workers_join(&w[k]);
  return bad;
}
