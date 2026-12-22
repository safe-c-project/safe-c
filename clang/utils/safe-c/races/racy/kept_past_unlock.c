// A pointer into a guarded array kept past the unlock, written while another
// thread holds the lock.
#include <stdlib.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
long table[4] _Guarded_by(lock);
static int locked(struct job *_Owned j) {
  int n = j->n;
  free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&lock); table[1]++; mutex_unlock(&lock); }
  return 0;
}
static int kept(struct job *_Owned j) {
  int n = j->n;
  free(j);
  mutex_lock(&lock);
  long *p = &table[1];
  mutex_unlock(&lock);
  for (int i = 0; i < n; i++) (*p)++;
  return 0;
}
int main(void) {
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->n = 100000;
    workers_spawn(&w[k], k ? kept : locked, j);
  }
  for (int k = 0; k < 2; k++) workers_join(&w[k]);
  return 0;
}
