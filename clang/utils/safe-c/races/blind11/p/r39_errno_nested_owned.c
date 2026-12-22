// main's errno address in an owned struct inside the job (job -> owned ctx -> int *_Static); the thread writes it while main reads errno
#include <stdlib.h>
#include <errno.h>
struct ctx { int *_Static err; int tries; };
struct job { int n; struct ctx *_Owned _Nullable c; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static void fail(struct ctx *c, int code) { *c->err = code; c->tries++; }
static int w(struct job *_Owned j) {
  int n = j->n;
  struct ctx *_Owned _Nullable c = _Take(j->c);
  free(j);
  if (!c) return 1;
  for (int i = 0; i < n; i++) fail(c, (i & 1) ? EIO : EAGAIN);
  free(c);
  return 0;
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  struct ctx *_Owned _Nullable c = calloc(1, sizeof *c);
  if (!j || !c) { free(j); free(c); return 1; }
  c->err = &errno;
  j->n = 2000000;
  j->c = c;
  struct workers a = {};
  workers_spawn(&a, w, j);
  long seen = 0;
  for (int i = 0; i < 2000000; i++) seen += errno;
  workers_join(&a);
  return seen == 1;
}
