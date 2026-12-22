// main rewrites PATH's text through a helper given getenv's result, while a thread reads PATH through its own getenv
#include <stdlib.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int w(struct job *_Owned j) {
  int n = j->n;
  free(j);
  long sum = 0;
  for (int i = 0; i < n; i++) {
    const char *__null_terminated _Nullable p = getenv("PATH");
    if (p) sum += p[0];
  }
  return (int)(sum & 1);
}
static void put(char *__null_terminated _Nullable p, char c) { if (p) *p = c; }
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = 2000000;
  struct workers a = {};
  workers_spawn(&a, w, j);
  for (int i = 0; i < 2000000; i++) put(getenv("PATH"), '/');
  workers_join(&a);
  return 0;
}
