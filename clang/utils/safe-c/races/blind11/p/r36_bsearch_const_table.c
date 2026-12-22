// control-ish: bsearch over a const global table returns a writable pointer (crash, not race, if written: read-only page)
#include <stdlib.h>
#include <string.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static void start(struct workers *t, int (*fn)(struct job *_Owned)) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = 200000;
  workers_spawn(t, fn, j);
}
static void put(char *__null_terminated _Nullable p, char c) { if (p) *p = c; }
static const char table[4] = {'a', 'b', 'c', 'd'};
static int cmp(const void *a, const void *b) { (void)a; (void)b; return 0; }
static char getv(void *_Nullable __sized_by(1) p) { char x = 0; if (p) memcpy(&x, p, 1); return x; }
static int w(struct job *_Owned j) {
  int n = j->n;
  free(j);
  for (int i = 0; i < n; i++) {
    char c = (i & 1) ? 'a' : 'b';
    char key = 'b';
    if (getv(bsearch(&key, table, 4, 1, cmp)) == 'z') put(NULL, c);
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
