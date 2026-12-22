// each job carries a _Static pointer to mach_task_self_; two threads write through it
#include <stdatomic.h>
#include <stdlib.h>
#include <mach/mach.h>
struct job { mach_port_t *_Static p; int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static int work(struct job *_Owned j) {
  int n = j->n; mach_port_t *p = j->p; mach_port_t saved = *p;
  for (int i = 0; i < n; i++) { *p = saved; atomic_signal_fence(memory_order_seq_cst); }
  free(j);
  return 0;
}
static void start(struct workers *w) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  j->p = &mach_task_self_;
  workers_spawn(w, work, j);
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a);
  start(&b);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
