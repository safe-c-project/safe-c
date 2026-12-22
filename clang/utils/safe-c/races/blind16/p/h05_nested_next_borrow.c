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
  struct job *_Owned _Nullable j = mkjob(); if (!j) return 1;
  j->next = calloc(1, sizeof(struct sub)); if (j->next) j->next->p = calloc(1, sizeof(int));
  struct sub *_Nullable inner = j->next;
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int n = 0; inner && inner->p && n < 100000; n++) inner->p[0]++;
  return workers_join(&w);
}
