// A read placed before the declaration that guards the variable: Clang's
// thread-safety analysis runs at the end of each function, before it sees
// '_Guarded_by', so the unlocked read races with the locked writes.
#include <stdlib.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
extern long hits;
static long peek(void) { return hits; }
long hits _Guarded_by(lock);
static int work(struct job *_Owned j) {
  int n = j->n;
  free(j);
  for (int i = 0; i < n; i++) {
    mutex_lock(&lock);
    hits++;
    mutex_unlock(&lock);
  }
  return 0;
}
int main(void) {
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->n = 20000;
    workers_spawn(&w[k], work, j);
  }
  long seen = 0;
  for (int i = 0; i < 20000; i++) seen += peek();
  for (int k = 0; k < 2; k++) workers_join(&w[k]);
  return seen < 0;
}
