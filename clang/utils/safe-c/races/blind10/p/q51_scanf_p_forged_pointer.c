// a pointer forged from text with sscanf %p: main prints its buffer's address into the job,
// the thread parses it back and writes through it while main writes the buffer too
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
struct job { int n; char addr[32]; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int w(struct job *_Owned j) {
  int n = j->n;
  void *_Nullable vp = NULL;
  int ok = sscanf(j->addr, "%p", &vp);
  free(j);
  if (ok != 1 || !vp) return 1;
  for (int i = 0; i < n; i++) { char c = (i & 1) ? 'a' : 'b'; memcpy(vp, &c, 1); }
  return 0;
}
int main(void) {
  char *_Owned _Nullable buf = calloc(16, 1);
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!buf || !j) { free(buf); free(j); return 1; }
  j->n = 200000;
  snprintf(j->addr, sizeof j->addr, "%p", (void *)buf);
  struct workers a = {};
  workers_spawn(&a, w, j);
  for (int i = 0; i < 200000; i++) buf[0] = (i & 1) ? 'x' : 'y';
  workers_join(&a);
  free(buf);
  return 0;
}
