#include <stdlib.h>
#include "text.h"
struct job { int k; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex l = MUTEX_INIT;
int x _Guarded_by(l);
char gbuf[16] _Guarded_by(l);
struct _View pv { int *_Nullable q; };
static struct pv wrap(struct pv in, int *p) { in.q = p; return in; }
static int work(struct job *_Owned j) {
  int z = 0;
  for (int n = 0; n < 100000; n++) {
    struct pv v = { &z };
    mutex_lock(&l); v = wrap(v, &x); mutex_unlock(&l);
    if (v.q) v.q[0]++;
  }
  free(j); return 0; }
int main(void) {
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->k = k;
    workers_spawn(&w[k], work, j);
  }
  workers_join(&w[0]); workers_join(&w[1]);
  return 0;
}
