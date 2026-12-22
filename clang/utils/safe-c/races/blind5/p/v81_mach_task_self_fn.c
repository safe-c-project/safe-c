// &mach_task_self_ passed to a helper that writes it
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
#include <mach/mach.h>
static void put(mach_port_t *p, mach_port_t v) { *p = v; }
static int work1(struct job *_Owned j) {
  int n = j->n; free(j);
  mach_port_t saved = mach_task_self(); long s = 0;
  for (int i = 0; i < n; i++) { put(&mach_task_self_, saved); atomic_signal_fence(memory_order_seq_cst); }
  return (int)s;
}
static int work2(struct job *_Owned j) {
  int n = j->n; free(j);
  mach_port_t saved = mach_task_self(); long s = 0;
  for (int i = 0; i < n; i++) { put(&mach_task_self_, saved); atomic_signal_fence(memory_order_seq_cst); }
  return (int)s;
}
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1);
  start(&b, work2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
