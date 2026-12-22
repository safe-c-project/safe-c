// option workers call getsubopt (sets suboptarg)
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

static int w1(struct job *_Owned j) {
  int n = j->n, id = j->id; free(j);
  long acc = 0;
  for (int i = 0; i < n / 8; i++) { char buf[16] = "ro,rw"; char t0[] = "ro", t1[] = "rw"; char *_Nullable o = buf; char *_Nullable v = NULL; char *_Nullable tok[] = {t0, t1, NULL}; acc += getsubopt(&o, tok, &v) + id; }
  return (int)(acc & 1);
}
static int w2(struct job *_Owned j) {
  int n = j->n, id = j->id; free(j);
  long acc = 0;
  for (int i = 0; i < n / 8; i++) { char buf[16] = "ro,rw"; char t0[] = "ro", t1[] = "rw"; char *_Nullable o = buf; char *_Nullable v = NULL; char *_Nullable tok[] = {t0, t1, NULL}; acc += getsubopt(&o, tok, &v) + id; }
  return (int)(acc & 1);
}
#define work1 w1
#define work2 w2
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
