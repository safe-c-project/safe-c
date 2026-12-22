// main's Apple parameter with writable strings; threads memcpy into apple[0]
#include <stdlib.h>
struct job { int n; char *__null_terminated _Static s; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static void start(struct workers *t, int (*fn)(struct job *_Owned), char *__null_terminated _Static s) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = 200000;
  j->s = s;
  workers_spawn(t, fn, j);
}
#include <string.h>
static int w(struct job *_Owned j) {
  int n = j->n;
  char *__null_terminated _Static s = j->s;
  free(j);
  for (int i = 0; i < n; i++) { char c = (i & 1) ? 'a' : 'b'; memcpy(__null_terminated_to_indexable(s), &c, 1); }
  return 0;
}
int main(int argc, const char *__null_terminated _Static const *__counted_by(argc) argv,
         const char *__null_terminated _Static const *__null_terminated envp,
         char *__null_terminated _Static const *__null_terminated apple) {
  (void)argv; (void)envp;
  if (!apple[0]) return 0;
  struct workers a = {}, b = {};
  start(&a, w, apple[0]);
  start(&b, w, apple[0]);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
