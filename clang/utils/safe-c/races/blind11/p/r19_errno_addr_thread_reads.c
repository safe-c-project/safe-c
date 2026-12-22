// main's errno address ('&errno', a per-thread variable) goes into a job as 'int *_Static'; the thread reads main's errno while main sets it
#include <stdlib.h>
#include <errno.h>
struct job { int n; int *_Static ip; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int w(struct job *_Owned j) {
  int n = j->n;
  int *_Static ip = j->ip;
  free(j);
  long sum = 0;
  for (int i = 0; i < n; i++) sum += *ip;
  return (int)(sum & 1);
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->n = 2000000;
  j->ip = &errno;
  struct workers a = {};
  workers_spawn(&a, w, j);
  for (int i = 0; i < 2000000; i++) errno = i & 7;
  workers_join(&a);
  return 0;
}
