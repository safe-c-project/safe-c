// memchr over a guarded array, under its lock, goes into a job's 'const void *_Static'; the thread reads it without the lock while main writes it under the lock
#include <stdlib.h>
#include <string.h>
struct job { int n; const void * _Static _Nullable __sized_by(1) v; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
char g[8] _Guarded_by(lock) = "aaaaaaa";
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
  mutex_lock(&lock); j->v = memchr(g, 'a', 8); mutex_unlock(&lock);
  struct workers a = {};
  workers_spawn(&a, w, j);
  for (int i = 0; i < 2000000; i++) { mutex_lock(&lock); g[0] = (char)('a' + (i & 1)); mutex_unlock(&lock); }
  workers_join(&a);
  return 0;
}
