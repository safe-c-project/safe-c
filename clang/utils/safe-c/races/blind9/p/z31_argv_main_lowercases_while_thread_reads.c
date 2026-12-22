// main lower-cases argv[0] in a helper while a worker reads it (realistic option parsing)
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; char *__null_terminated _Static s; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static void start(struct workers *t, int (*fn)(struct job *_Owned), char *__null_terminated _Static s) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  j->s = s;
  workers_spawn(t, fn, j);
}
static int w(struct job *_Owned j) { int n = j->n; char *__null_terminated _Static s = j->s; free(j);
  long sum = 0;
  for (int i = 0; i < n * 10; i++) sum += *s;
  return (int)(sum & 1); }
static void lower(char *__null_terminated p) { for (; *p; p++) if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32); else if (*p == '/') *p = '/'; }
int main(int argc, char *__null_terminated _Static const *__counted_by(argc) argv) {
  if (argc < 1) return 0;
  struct workers a = {};
  start(&a, w, argv[0]);
  for (int i = 0; i < 200000; i++) lower(argv[0]);
  workers_join(&a);
  return 0;
}
