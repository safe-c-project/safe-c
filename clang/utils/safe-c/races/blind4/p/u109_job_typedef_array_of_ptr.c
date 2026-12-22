// THREAD_JOB is a typedef of an array of plain pointers
#include <stdlib.h>
#include <stdatomic.h>
typedef long *_Nullable pair[1];
#define THREAD_NAME workers
#define THREAD_JOB pair
#include "thread.h"
#define N 200000
static int work(pair *_Owned j) {
  long *_Nullable p = (*j)[0];
  for (int i = 0; i < N; i++) if (p) (*p)++;
  free(j);
  return 0;
}
int main(void) {
  long *_Owned _Nullable buf = calloc(1, sizeof *buf);
  if (!buf) return 1;
  pair *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) { free(buf); return 1; }
  (*j)[0] = buf;
  struct workers w = {};
  workers_spawn(&w, work, j);
  for (int i = 0; i < N; i++) (*buf)++;
  workers_join(&w);
  long r = *buf; free(buf);
  return (int)(r & 1);
}
