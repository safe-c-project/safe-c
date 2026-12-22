#include <stdlib.h>
#include <stdio.h>
struct job { FILE *_Owned _Nullable f; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) {
  FILE *_Owned _Nullable f = _Take(j->f);
  for (int n = 0; f && n < 2000; n++) { fputs("abcdefgh", f); fflush(f); rewind(f); }
  if (f) fclose(f);
  free(j); return 0;
}
int main(void) {
  char buf[64] = {0};
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->f = fmemopen(buf, sizeof buf, "w");
  struct workers w = {}; workers_spawn(&w, work, j);
  long s = 0;
  for (int n = 0; n < 200000; n++) { s += buf[0]; buf[1] = 'z'; }
  workers_join(&w);
  return (int)(s & 1);
}
