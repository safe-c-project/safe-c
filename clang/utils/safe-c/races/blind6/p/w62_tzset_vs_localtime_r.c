// one thread calls tzset repeatedly while another converts times with localtime_r
#include <time.h>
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
static int setter(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n / 20; i++) tzset(); return 0; }
static int conv(struct job *_Owned j) {
  int n = j->n; free(j);
  long s = 0;
  for (int i = 0; i < n / 20; i++) { time_t t = (time_t)i * 3600; struct tm tm = {0}; if (localtime_r(&t, &tm)) s += tm.tm_hour; }
  return (int)(s & 1);
}
#define work1 setter
#define work2 conv
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
