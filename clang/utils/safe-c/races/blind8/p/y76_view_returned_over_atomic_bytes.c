// a function returns a byte _View over its void * parameter; given an _Atomic global, then cleared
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
struct _View bytes { void *__sized_by(n) p; size_t n; };
static struct bytes as_bytes(void *__sized_by(k) q, size_t k) { struct bytes b = { q, k }; return b; }
static _Atomic long g;
static int w1(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) { struct bytes b = as_bytes(&g, sizeof g); memset(b.p, 0, b.n); } return 0; }
static int w2(struct job *_Owned j) { int n = j->n; free(j); for (int i = 0; i < n; i++) atomic_fetch_add(&g, 1); return 0; }
#define work1 w1
#define work2 w2
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
