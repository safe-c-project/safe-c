// a job's _Static pointer to a global struct of _Atomic fields; the thread copies it whole
#include <stdatomic.h>
#include <stdlib.h>
struct S { _Atomic long a; };
struct S g;
struct job { int n; int add; struct S *_Static p; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) {
  int n = j->n; int add = j->add; struct S *p = j->p; long t = 0;
  for (int i = 0; i < n; i++) { if (add) atomic_fetch_add(&p->a, 1); else { struct S c = *p; t += atomic_load(&c.a); } }
  free(j);
  return (int)(t & 1);
}
int main(void) {
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->n = 200000; j->add = k; j->p = &g;
    workers_spawn(&w[k], work, j);
  }
  workers_join(&w[0]);
  workers_join(&w[1]);
  return 0;
}
