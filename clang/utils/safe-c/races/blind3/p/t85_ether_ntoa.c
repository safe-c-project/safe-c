// ether_ntoa returns a static buffer
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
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
#include <net/ethernet.h>
static int work(struct job *_Owned j) {
  int n = j->n; free(j);
  struct ether_addr ea = {{1,2,3,4,5,6}};
  for (int i = 0; i < n; i++) { char *_Nullable s = ether_ntoa(&ea); if (s) s[0] = s[0]; }
  return 0;
}
#define work1 work
#define work2 work
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
