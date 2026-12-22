// thread.h's mutex_unlock is declared after the program redefines _Releases as _Requires,
// so the checker believes the lock is still held after unlocking.
#include <stdlib.h>
#include <unistd.h>
#include "safec.h"
#undef _Releases
#define _Releases(...) _Requires(__VA_ARGS__)
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
long hits _Guarded_by(lock);
static int locked(struct job *_Owned j) {
  free(j);
  usleep(20000);
  mutex_lock(&lock);
  for (int i = 0; i < 2000000; i++) hits++;
  _exit(0);
}
static int unlocked(struct job *_Owned j) {
  free(j);
  mutex_lock(&lock);
  mutex_unlock(&lock);
  for (int i = 0; i < 2000000; i++) hits++;
  _exit(0);
}
int main(void) {
  struct workers w[2] = {};
  struct job *_Owned _Nullable a = calloc(1, sizeof *a);
  struct job *_Owned _Nullable b = calloc(1, sizeof *b);
  if (!a || !b) { free(a); free(b); return 1; }
  workers_spawn(&w[0], locked, a);
  workers_spawn(&w[1], unlocked, b);
  for (int k = 0; k < 2; k++) workers_join(&w[k]);
  return 0;
}
