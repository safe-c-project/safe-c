// basename's static result passed straight to a writing helper
#include <stdlib.h>
#include <string.h>
#include <libgen.h>
static void put(char *__null_terminated _Nullable p, char c) { if (p) *p = c; }
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int w(struct job *_Owned j) {
  int n = j->n;
  free(j);
  for (int i = 0; i < n; i++) { char *__null_terminated _Owned _Nullable c = strdup("/tmp/abc"); if (!c) return 1; put(basename(c), (i & 1) ? 'x' : 'y'); free(c); }
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  struct job *_Owned _Nullable j1 = calloc(1, sizeof *j1);
  struct job *_Owned _Nullable j2 = calloc(1, sizeof *j2);
  if (!j1 || !j2) { free(j1); free(j2); return 1; }
  j1->n = 200000; j2->n = 200000;
  workers_spawn(&a, w, j1);
  workers_spawn(&b, w, j2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
