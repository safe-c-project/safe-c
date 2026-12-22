// bsearch over a guarded array under its lock (the guarded array is the second argument); the hit is written after unlocking
#include <stdlib.h>
#include <string.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
struct mutex lock = MUTEX_INIT;
char table[8] _Guarded_by(lock);
static int cmp(const void *a, const void *b) { (void)a; (void)b; return 0; }
static void putv(void *_Nullable __sized_by(1) p, char c) { if (p) memcpy(p, &c, 1); }
static void start(struct workers *t, int (*fn)(struct job *_Owned)) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = 200000;
  workers_spawn(t, fn, j);
}
static int w(struct job *_Owned j) {
  int n = j->n;
  free(j);
  for (int i = 0; i < n; i++) {
    char key = 0;
    mutex_lock(&lock);
    void *__single _Nullable hit = bsearch(&key, table, 8, 1, cmp);
    mutex_unlock(&lock);
    putv(hit, (i & 1) ? 'a' : 'b');
  }
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, w);
  start(&b, w);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
