// realistic-ish: a worker reports failure by setting the spawner's errno through a saved 'int *_Static' (from __error()); main polls errno meanwhile
#include <stdlib.h>
#include <errno.h>
struct job { int n; int *_Static err; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static void fail(int *e, int code) { *e = code; }
static int w(struct job *_Owned j) {
  int n = j->n;
  int *_Static err = j->err;
  free(j);
  for (int i = 0; i < n; i++) fail(err, (i & 1) ? EINVAL : ENOENT);
  return 0;
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = 2000000;
  j->err = __error();
  struct workers a = {};
  workers_spawn(&a, w, j);
  long seen = 0;
  for (int i = 0; i < 2000000; i++) seen += errno;
  workers_join(&a);
  return seen == 1;
}
