// a function whose result is 'int *_Static' returns __error(); main's errno goes into two jobs and both threads write it
#include <stdlib.h>
#include <errno.h>
struct job { int n; int *_Static ip; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int *_Static my_errno(void) { return __error(); }
static void set(int *p, int v) { *p = v; }
static void start(struct workers *t, int (*fn)(struct job *_Owned)) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = 200000;
  j->ip = my_errno();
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
  start(&a, w);
  start(&b, w);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
