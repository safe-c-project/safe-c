// Included in the plain builds of racy/ (RACES_PLAIN=1): every thread waits, at most 1 s, until a second
// thread is alive before it runs. ThreadSanitizer reuses the slot of a thread that has exited, and a thread on
// a reused slot is ordered after the old one, so when one racing thread finished before the other started
// (a busy CI runner) the race went unreported. The wait uses relaxed atomics, which give TSan no ordering.
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <unistd.h>
static _Atomic int overlap_started;
struct overlap_job { void *(*fn)(void *); void *arg; };
static void *overlap_start(void *p) {
  struct overlap_job j = *(struct overlap_job *)p;
  free(p);
  atomic_fetch_add_explicit(&overlap_started, 1, memory_order_relaxed);
  for (int i = 0; i < 1000 && atomic_load_explicit(&overlap_started, memory_order_relaxed) < 2; i++)
    usleep(1000);
  return j.fn(j.arg);
}
static int overlap_create(pthread_t *t, const pthread_attr_t *a, void *(*fn)(void *), void *arg) {
  struct overlap_job *j = malloc(sizeof *j);
  if (!j) return -1;
  j->fn = fn;
  j->arg = arg;
  return pthread_create(t, a, overlap_start, j);
}
#define pthread_create overlap_create
