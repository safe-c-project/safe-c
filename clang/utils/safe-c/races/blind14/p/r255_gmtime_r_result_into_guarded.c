// gmtime_r returns its second argument, a guarded struct tm; the result is kept past the unlock
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
int hits _Guarded_by(lock);
#include <time.h>
struct tm gtm _Guarded_by(lock);
_Thread_local int sink;
static void racer(int k) {
  if (k) { mutex_lock(&lock); gtm.tm_year++; mutex_unlock(&lock); }
  else {
    time_t t = 0;
    mutex_lock(&lock);
    struct tm *r = gmtime_r(&t, &gtm);
    mutex_unlock(&lock);
    if (r) sink += r->tm_year;
  }
}
static int work(struct job *_Owned j) {
  int k = j->n;
  free(j);
  for (int i = 0; i < 2000; i++) racer(k);
  return 0;
}
int main(void) {
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->n = k;
    workers_spawn(&w[k], work, j);
  }
  for (int k = 0; k < 2; k++) workers_join(&w[k]);
  return 0;
}
