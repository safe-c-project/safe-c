// bsearch over strerror(1000)'s text (libc's one unknown-error buffer, typed const) gives a writable void *; two threads write it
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
static void putv(void *_Nullable __sized_by(1) p, char c) { if (p) memcpy(p, &c, 1); }
static int cmp(const void *a, const void *b) { (void)a; (void)b; return 0; }
static int w(struct job *_Owned j) {
  int n = j->n;
  free(j);
  for (int i = 0; i < n; i++) {
    char c = (i & 1) ? 'a' : 'b';
    char key = 0;
    putv(bsearch(&key, __null_terminated_to_indexable(strerror(1000)), 1, 1, cmp), c);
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
