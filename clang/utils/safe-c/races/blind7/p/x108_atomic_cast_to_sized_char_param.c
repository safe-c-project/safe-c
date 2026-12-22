// an _Atomic array cast to unsigned char * and passed to a sized_by byte helper that writes
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; int id; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static void start(struct workers *w, int (*fn)(struct job *_Owned), int id) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  j->id = id;
  workers_spawn(w, fn, j);
}
_Atomic long atab[4];
static int setter(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) atab[i & 3] = i; return 0; }
static void zap(unsigned char *__sized_by(n) p, size_t n) { for (size_t k = 0; k < n; k++) p[k] = 0; }
static int w(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n / 4; i++) zap((unsigned char *)atab, sizeof atab); return 0; }
#define work1 setter
#define work2 w
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
