// memchr over '&ti' kept in a 'const void *_Static' local first, then moved into the job; the thread reads main's _Thread_local while main writes it
#include <stdlib.h>
#include <string.h>
struct job { int n; const void *_Static _Nullable __sized_by(1) v; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
_Thread_local int ti;
static int w(struct job *_Owned j) {
  int n = j->n;
  const void *_Static _Nullable __sized_by(1) v = j->v;
  free(j);
  long sum = 0;
  for (int i = 0; i < n; i++) { char x = 0; if (v) memcpy(&x, v, 1); sum += x; }
  return (int)(sum & 1);
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  const void *_Static _Nullable __sized_by(1) p = memchr(&ti, 0, sizeof ti);
  j->n = 2000000;
  j->v = p;
  struct workers a = {};
  workers_spawn(&a, w, j);
  for (int i = 0; i < 2000000; i++) ti = i;
  workers_join(&a);
  return 0;
}
