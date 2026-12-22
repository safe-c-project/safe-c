// one thread switches the locale while another reads setlocale's query result
#include <locale.h>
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
static int setter(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n / 10; i++) setlocale(LC_ALL, (i & 1) ? "C" : "en_US.UTF-8");
  return 0;
}
static int reader(struct job *_Owned j) {
  int n = j->n; free(j);
  long s = 0;
  for (int i = 0; i < n / 10; i++) { s += setlocale(LC_ALL, NULL) ? 1 : 0; }
  return (int)(s & 1);
}
#define work1 setter
#define work2 reader
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
