// realistic: a per-thread scratch line buffer; main formats into it and hands the worker "the rest of the line" found with memchr, then keeps formatting
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; const void *_Static _Nullable __sized_by(1) rest; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
_Thread_local char line[64];
static int w(struct job *_Owned j) {
  int n = j->n;
  const void *_Static _Nullable __sized_by(1) rest = j->rest;
  free(j);
  int spaces = 0;
  for (int i = 0; i < n; i++) { char x = 0; if (rest) memcpy(&x, rest, 1); spaces += x == ' '; }
  return spaces > 0;
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  snprintf(line, sizeof line, "key value");
  j->n = 2000000;
  j->rest = memchr(line, ' ', sizeof line);
  struct workers a = {};
  workers_spawn(&a, w, j);
  for (int i = 0; i < 2000000; i++) line[3] = (i & 1) ? ' ' : '=';
  workers_join(&a);
  return 0;
}
