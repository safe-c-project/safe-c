// a parser keeps a counted pointer to the guarded input buffer, taken under the lock, and scans it after unlocking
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
static int filler(struct job *_Owned j) {
  int n = j->n; free(j);
  for (int i = 0; i < n; i++) { mutex_lock(&plock); for (int k = 0; k < 64; k++) packet[k] = (unsigned char)(i + k); mutex_unlock(&plock); }
  return 0;
}
static int parser(struct job *_Owned j) {
  int n = j->n; free(j);
  long s = 0;
  for (int i = 0; i < n; i++) {
    size_t len = 64;
    mutex_lock(&plock);
    unsigned char *__counted_by(len) p = packet;
    mutex_unlock(&plock);
    for (size_t k = 0; k < len; k++) s += p[k];
  }
  return (int)(s & 1);
}
#define work1 filler
#define work2 parser
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
