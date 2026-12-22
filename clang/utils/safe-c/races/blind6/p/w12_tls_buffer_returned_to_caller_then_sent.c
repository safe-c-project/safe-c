// a strerror-like helper returns its _Thread_local buffer; the caller puts the text in a job for another thread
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
static _Thread_local int last_code[4];
static const int *describe(int code) { last_code[0] = code; return &last_code[0]; }
struct mjob { const int *_Static msg; int n; };
#undef THREAD_NAME
#define THREAD_NAME printers
#define THREAD_JOB struct mjob
#include "thread.h"
static int printer(struct mjob *_Owned j) {
  int n = j->n; const int *m = j->msg; free(j);
  long s = 0;
  for (int i = 0; i < n; i++) s += *m;
  return (int)(s & 1);
}
static int work1(struct job *_Owned j) { free(j); return 0; }
static int work2(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  struct mjob *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->msg = describe(1);
  j->n = N;
  struct printers p = {};
  printers_spawn(&p, printer, j);
  for (int i = 0; i < N; i++) describe(i);
  printers_join(&p);
  return 0;
}
