// a function returns its borrow parameter as T *_Static; main's stack slot goes to a global-free job via a static field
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
static long *_Static launder(long *p) { return p; }
struct sjob { long *_Static p; int n; };
#define THREAD_NAME sw
#define THREAD_JOB struct sjob
#include "thread.h"
static int swork(struct sjob *_Owned j) { long *p = j->p; int n = j->n; for (int i = 0; i < n; i++) (*p)++; free(j); return 0; }
static int work(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  long local = 0;
  struct sjob *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->p = launder(&local);
  j->n = N;
  struct sw w = {};
  sw_spawn(&w, swork, j);
  for (int i = 0; i < N; i++) local++;
  sw_join(&w);
  return (int)local & 1;
}
