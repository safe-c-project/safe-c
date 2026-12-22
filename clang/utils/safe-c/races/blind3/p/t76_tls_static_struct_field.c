// a _Thread_local address through a struct with a _Static field, copied out

#include <stdlib.h>
_Thread_local long tls;
_Thread_local long tlsa[4];
struct job { int n; long *_Static p; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct H { long *_Static q; };
static int work(struct job *_Owned j) {
  int n = j->n; long *p = j->p; long t = 0;
  for (int i = 0; i < n; i++) t += *p;
  free(j);
  return (int)(t & 1);
}
int main(void) {
  struct workers w = {};
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = 200000;
  j->p = ((struct H){ &tls }).q;
  workers_spawn(&w, work, j);
  for (int i = 0; i < 200000; i++) { tls++; tlsa[1]++; }
  workers_join(&w);
  return 0;
}
