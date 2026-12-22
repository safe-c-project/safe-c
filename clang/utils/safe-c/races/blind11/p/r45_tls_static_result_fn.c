// a function whose result is 'int *_Static' returns the address of a _Thread_local (as my_errno does with __error())
#include <stdlib.h>
struct job { int n; int *_Static ip; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
_Thread_local int tl;
static int *_Static mine(void) { return &tl; }
static void set(int *p, int v) { *p = v; }
static int w(struct job *_Owned j) {
  int n = j->n;
  int *_Static ip = j->ip;
  free(j);
  for (int i = 0; i < n; i++) set(ip, i);
  return 0;
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = 2000000;
  j->ip = mine();
  struct workers a = {};
  workers_spawn(&a, w, j);
  long sum = 0;
  for (int i = 0; i < 2000000; i++) sum += tl;
  workers_join(&a);
  return (int)(sum & 1);
}
