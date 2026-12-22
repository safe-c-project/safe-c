// realistic: each worker splits its path argument at the first '/' in place (and puts it back), via a helper given strchr's result
#include <stdlib.h>
#include <string.h>

struct job { int n; const char *__null_terminated _Static s; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static void start(struct workers *t, int (*fn)(struct job *_Owned), const char *__null_terminated _Static s) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = 200000;
  j->s = s;
  workers_spawn(t, fn, j);
}
static void blank(char *__null_terminated _Nullable p) { if (p) *p = ' '; }
static void restore(char *__null_terminated _Nullable p) { if (p) *p = '/'; }
static int w(struct job *_Owned j) {
  int n = j->n;
  const char *__null_terminated _Static s = j->s;
  free(j);
  for (int i = 0; i < n; i++) { if (i & 1) blank(strchr(s, '/')); else restore(strchr(s, ' ')); }
  return 0;
}
int main(int argc, const char *__null_terminated _Static const *__counted_by(argc) argv) {
  if (argc < 1) return 0;
  struct workers a = {}, b = {};
  start(&a, w, argv[0]);
  start(&b, w, argv[0]);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
