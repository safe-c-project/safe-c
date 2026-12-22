// basename's static result buffer written by both threads
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static void start(struct workers *w, int (*fn)(struct job *_Owned)) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  workers_spawn(w, fn, j);
}
#include <libgen.h>
static int work(struct job *_Owned j) { int n = j->n; free(j);
  for (int i = 0; i < n / 10; i++) { char path[16] = "/a/bcd"; char *_Nullable s = basename(path); if (s && s[0]) s[0] = (char)('A' + (i & 1)); }
  return 0; }
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
