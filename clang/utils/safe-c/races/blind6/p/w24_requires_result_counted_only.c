// as w20, but only the result is counted (the parameter is a plain bidi pointer): header(packet) returns a borrow into guarded data
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
struct job { int n; int id; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
#define N 200000
static void start(struct workers *w, int (*fn)(struct job *_Owned), int id) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) abort();
  j->n = N;
  j->id = id;
  workers_spawn(w, fn, j);
}
struct mutex plock = MUTEX_INIT;
unsigned char packet[64] _Guarded_by(plock);
static unsigned char *__counted_by(8) header(unsigned char *__bidi_indexable buf, size_t n) _Requires(plock) {
  (void)n;
  return buf;
}
static int filler(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&plock); for (int k = 0; k < 64; k++) packet[k] = (unsigned char)(i + k); mutex_unlock(&plock); }
  return 0;
}
static int reader(struct job *_Owned j) {
  int n = j->n; free(j);
  long s = 0;
  for (int i = 0; i < n; i++) {
    mutex_lock(&plock);
    unsigned char *__counted_by(8) h = header(packet, sizeof packet);
    mutex_unlock(&plock);
    for (int k = 0; k < 8; k++) s += h[k];
  }
  return (int)(s & 1);
}
#define work1 filler
#define work2 reader
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
