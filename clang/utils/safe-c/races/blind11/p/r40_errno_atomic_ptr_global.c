// a thread publishes &errno in an _Atomic pointer global; the other thread writes it with a helper
#include <stdlib.h>
#include <errno.h>
#include <stdatomic.h>
struct job { int n; int id; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
_Atomic(int *_Static _Nullable) slot;
static void set(int *p, int v) { *p = v; }
static int w(struct job *_Owned j) {
  int n = j->n, id = j->id;
  free(j);
  if (id == 0) {
    atomic_store(&slot, &errno);
    long sum = 0;
    for (int i = 0; i < n; i++) { errno = i & 3; sum += errno; }
    return (int)(sum & 1);
  }
  int *_Static _Nullable p = NULL;
  while (!(p = atomic_load(&slot))) {}
  for (int i = 0; i < n; i++) set(p, 7);
  return 0;
}
static void start(struct workers *t, int id) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = 2000000;
  j->id = id;
  workers_spawn(t, w, j);
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, 0);
  start(&b, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
