// a _Requires helper on a __null_terminated parameter returns it; used after unlock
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
struct mutex tlock = MUTEX_INIT;
long table[4] _Guarded_by(tlock);
char text[32] _Guarded_by(tlock);
static int writer(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) { mutex_lock(&tlock); table[i & 3] = i; text[i & 15] = (char)(65 + (i & 7)); mutex_unlock(&tlock); } return 0; }
static const char *__null_terminated skipsp(const char *__null_terminated s) _Requires(tlock) { while (*s == 32) s++; return s; }
static int reader(struct job *_Owned j) {
  int n = j->n; free(j);
  long s = 0;
  for (int i = 0; i < n; i++) {
    mutex_lock(&tlock);
    text[31] = 0; const char *__null_terminated p = skipsp(text);
    mutex_unlock(&tlock);
    s += *p;
  }
  return (int)(s & 1);
}
#define work1 writer
#define work2 reader
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
