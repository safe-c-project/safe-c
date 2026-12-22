// qsort over a global _Atomic array (plain element moves) while the other thread adds atomically
#include <stdlib.h>
#include <stdatomic.h>
struct job { int n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
_Atomic int arr[8];
static int cmp(const void *a, const void *b) { (void)a; (void)b; return 1; }
static int w(struct job *_Owned j) {
  int n = j->n;
  free(j);
  for (int i = 0; i < n; i++) {
    if (n == 2000) qsort(arr, 8, sizeof arr[0], cmp);
    else atomic_fetch_add(&arr[i & 7], 1);
  }
  return 0;
}
int main(void) {
  struct workers a = {}, b = {};
  struct job *_Owned _Nullable j1 = calloc(1, sizeof *j1);
  struct job *_Owned _Nullable j2 = calloc(1, sizeof *j2);
  if (!j1 || !j2) { free(j1); free(j2); return 1; }
  j1->n = 2000; j2->n = 2000000;
  workers_spawn(&a, w, j1);
  workers_spawn(&b, w, j2);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
