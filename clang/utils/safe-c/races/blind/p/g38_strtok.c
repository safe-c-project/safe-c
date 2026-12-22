// strtok keeps one hidden pointer for all threads, so one thread tokenizes another's stack buffer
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
static int work(struct job *_Owned j) { int n = j->n; free(j);
  for (int i = 0; i < n / 10; i++) {
    char buf[64] = "a,b,c,d,e,f,g,h";
    char *_Nullable t = strtok(buf, ",");
    while (t) { t[0] = 'x'; t = strtok(NULL, ","); }
  }
  return 0; }
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
