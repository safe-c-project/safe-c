// bsearch over a string literal into a writable void *: read-only data, so two threads writing it fault rather than race (checks the const drop on literals)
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
static void put(char *__null_terminated _Nullable p, char c) { if (p) *p = c; }
static void putv(void *_Nullable __sized_by(1) p, char c) { if (p) memcpy(p, &c, 1); }
static int cmp(const void *a, const void *b) { (void)a; (void)b; return 0; }
static int w(struct job *_Owned j) {
  int n = j->n;
  const char *__null_terminated _Static s = j->s;
  free(j);
  for (int i = 0; i < n; i++) {
    char c = (i & 1) ? 'a' : 'b';
    char key = 0;
    if (i == n) putv(bsearch(&key, "abc", 3, 1, cmp), c);
  }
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
