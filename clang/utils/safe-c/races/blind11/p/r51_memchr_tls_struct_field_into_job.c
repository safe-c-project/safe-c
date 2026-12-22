// memchr over a _Thread_local struct's array field goes into a job's 'const void *_Static'; the thread reads while main writes
#include <stdlib.h>
#include <string.h>
struct job { int n; const void * _Static _Nullable __sized_by(1) v; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct st { int id; char name[8]; };
_Thread_local struct st ts = {1, "aaaaaaa"};
static int cmp(const void *a, const void *b) { (void)a; (void)b; return 0; }
static int w(struct job *_Owned j) {
  int n = j->n;
  const void * _Static _Nullable __sized_by(1) v = j->v;
  free(j);
  long sum = 0;
  for (int i = 0; i < n; i++) { char x = 0; if (v) memcpy(&x, v, 1); sum += x; }
  return (int)(sum & 1);
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  char key = 0; (void)key; (void)cmp;
  j->n = 2000000;
  j->v = memchr(ts.name, 'a', 8);
  struct workers a = {};
  workers_spawn(&a, w, j);
  for (int i = 0; i < 2000000; i++) { ts.name[0] = (char)('a' + (i & 1)); }
  workers_join(&a);
  return 0;
}
