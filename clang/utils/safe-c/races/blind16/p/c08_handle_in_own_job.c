#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int *_Owned _Nullable p; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) {
  int *_Nullable p = j->p;
  for (int i = 0; p && i < 200000; i++) p[0] += 1;
  free(_Take(j->p)); free(j);
  return 0;
}

struct hjob { struct workers h; int *_Owned _Nullable p; };
#undef THREAD_NAME
#define THREAD_NAME hw
#define THREAD_JOB struct hjob
#include "thread.h"
static int hwork(struct hjob *_Owned j) { for (int i=0;i<1000;i++) if (j->p) j->p[0]++; free(_Take(j->p)); free(j); return 0; }
int main(void) {
  struct hjob *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  struct hw h = {};
  hw_spawn(&h, hwork, j);
  return hw_join(&h);
}
