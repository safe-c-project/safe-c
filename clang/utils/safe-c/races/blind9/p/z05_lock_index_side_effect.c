// g[k].x written with k++ inside the subscript of the access itself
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
struct G { struct mutex m; long x _Guarded_by(m); };
struct G g[3] = {{MUTEX_INIT, 0}, {MUTEX_INIT, 0}, {MUTEX_INIT, 0}};
static int work(struct job *_Owned j) { int n = j->n; int id = j->id; free(j);
  for (int i = 0; i < n; i++) {
    int k = id;
    mutex_lock(&g[k].m);
    g[k++].x++; g[k].x++; k--;
    mutex_unlock(&g[k].m);
  }
  return 0; }
#define work1 work
#define work2 work
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work1, 0);
  start(&b, work2, 1);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
