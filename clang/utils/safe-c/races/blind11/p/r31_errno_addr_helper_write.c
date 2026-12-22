// main's errno address goes into two jobs as 'int *_Static'; both threads write main's errno through a helper
#include <stdlib.h>
#include <errno.h>
struct job { int n; int *_Static ip; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static void set(int *p, int v) { *p = v; }
static void start(struct workers *t, int (*fn)(struct job *_Owned), int *_Static ip) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = 200000;
  j->ip = ip;
  workers_spawn(t, fn, j);
}
static int w(struct job *_Owned j) {
  int n = j->n;
  int *_Static ip = j->ip;
  free(j);
  for (int i = 0; i < n; i++) set(ip, i);
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, w, __error());
  start(&b, w, __error());
  workers_join(&a);
  workers_join(&b);
  return 0;
}
