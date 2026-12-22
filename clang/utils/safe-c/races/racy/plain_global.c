// A plain global two threads change with no lock (Rust's static mut).
#include <stdlib.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
long hits;
static int work(struct job *_Owned j) {
  int n = j->n;
  free(j);
  for (int i = 0; i < n; i++) hits++;
  return 0;
}
int main(void) {
  struct workers w[2] = {};
  for (int k = 0; k < 2; k++) {
    struct job *_Owned _Nullable j = calloc(1, sizeof *j);
    if (!j) return 1;
    j->n = 100000;
    workers_spawn(&w[k], work, j);
  }
  for (int k = 0; k < 2; k++) workers_join(&w[k]);
  return 0;
}
