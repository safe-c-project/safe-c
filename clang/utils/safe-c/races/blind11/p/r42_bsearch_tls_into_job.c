// bsearch over main's _Thread_local array; the hit goes into a job's 'void *_Static' field and the thread writes it while main reads
#include <stdlib.h>
#include <string.h>
struct job { int n; void *_Static _Nullable __sized_by(1) v; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
_Thread_local char tl[8];
static int cmp(const void *a, const void *b) { (void)a; (void)b; return 0; }
static int w(struct job *_Owned j) {
  int n = j->n;
  void *_Static _Nullable __sized_by(1) v = j->v;
  free(j);
  for (int i = 0; i < n; i++) { char c = (char)i; if (v) memcpy(v, &c, 1); }
  return 0;
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  char key = 0;
  j->n = 2000000;
  j->v = bsearch(&key, tl, 8, 1, cmp);
  struct workers a = {};
  workers_spawn(&a, w, j);
  long sum = 0;
  for (int i = 0; i < 2000000; i++) for (int k = 0; k < 8; k++) sum += tl[k];
  workers_join(&a);
  return (int)(sum & 1);
}
