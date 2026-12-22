// realistic: a guarded sorted table of records; workers look a record up with bsearch under the lock and bump its hit count after unlocking
#include <stdlib.h>
#include <string.h>
struct rec { int key; int hits; };
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
struct rec recs[4] _Guarded_by(lock);
static int cmp(const void *a, const void *b) { (void)a; (void)b; return 0; }
static void bump(void *_Nullable __sized_by(sizeof(struct rec)) p) {
  if (!p) return;
  struct rec r;
  memcpy(&r, p, sizeof r);
  r.hits++;
  memcpy(p, &r, sizeof r);
}
static void start(struct workers *t, int (*fn)(struct job *_Owned)) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = 200000;
  workers_spawn(t, fn, j);
}
static int w(struct job *_Owned j) {
  int n = j->n;
  free(j);
  for (int i = 0; i < n; i++) {
    struct rec key = {2, 0};
    mutex_lock(&lock);
    void *__single _Nullable hit = bsearch(&key, recs, 4, sizeof recs[0], cmp);
    mutex_unlock(&lock);
    bump(hit);
  }
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, w);
  start(&b, w);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
