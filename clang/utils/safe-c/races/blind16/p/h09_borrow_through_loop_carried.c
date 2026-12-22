#include <stdlib.h>
#include <stdio.h>
#include <string.h>
struct sub { int *_Owned _Nullable p; };
struct job { int *_Owned _Nullable p; struct sub *_Owned _Nullable next; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) {
  for (int n = 0; n < 100000; n++) {
    if (j->p) j->p[0]++;
    if (j->next && j->next->p) j->next->p[0]++;
  }
  free(_Take(j->p));
  if (j->next) { free(_Take(j->next->p)); free(_Take(j->next)); }
  free(j);
  return 0;
}
static struct job *_Owned _Nullable mkjob(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return NULL;
  j->p = calloc(1, sizeof(int));
  return j;
}
int main(void) {
  struct workers w[2] = {}; int *_Nullable b = NULL; int z = 0; b = &z;
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = mkjob(); if (!j) return 1;
    if (k == 0) b = j->p;
    workers_spawn(&w[k], work, j);
    if (k == 1) for (int n = 0; b && n < 100000; n++) b[0]++;
  }
  workers_join(&w[0]); workers_join(&w[1]);
  return 0;
}
