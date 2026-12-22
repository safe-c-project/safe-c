// bsearch over '&ti' (one _Thread_local int) gives a writable 'void *_Static' to main's per-thread counter; two threads bump it
#include <stdlib.h>
#include <string.h>
struct job { int n; void *_Static _Nullable __sized_by(sizeof(int)) v; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
_Thread_local int ti;
static int cmp(const void *a, const void *b) { (void)a; (void)b; return 0; }
static void bump(void *_Nullable __sized_by(sizeof(int)) p) {
  if (!p) return;
  int x;
  memcpy(&x, p, sizeof x);
  x++;
  memcpy(p, &x, sizeof x);
}
static void start(struct workers *t, int (*fn)(struct job *_Owned)) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  int key = 0;
  j->n = 200000;
  j->v = bsearch(&key, &ti, 1, sizeof ti, cmp);
  workers_spawn(t, fn, j);
}
static int w(struct job *_Owned j) {
  int n = j->n;
  void *_Static _Nullable __sized_by(sizeof(int)) v = j->v;
  free(j);
  for (int i = 0; i < n; i++) bump(v);
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, w);
  start(&b, w);
  workers_join(&a);
  workers_join(&b);
  return ti == 1;
}
