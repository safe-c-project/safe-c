// a job carries a borrowed pointer to a counter on main's stack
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
struct bjob { long *counter; int n; };
#undef THREAD_NAME
#define THREAD_NAME bumpers
#define THREAD_JOB struct bjob
#include "thread.h"
static int bumper(struct bjob *_Owned j) { int n = j->n; long *c = j->counter; free(j); for (int i = 0; i < n; i++) (*c)++; return 0; }
static int work1(struct job *_Owned j) { free(j); return 0; }
static int work2(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  long counter = 0;
  struct bjob *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->counter = &counter;
  j->n = N;
  struct bumpers b = {};
  bumpers_spawn(&b, bumper, j);
  for (int i = 0; i < N; i++) counter++;
  bumpers_join(&b);
  return (int)(counter & 1);
}
