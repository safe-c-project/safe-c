// the job carries a pointer to a _Requires function
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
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
struct mutex lock = MUTEX_INIT;
long hits _Guarded_by(lock);
static void bump(void) _Requires(&lock) { hits++; }
struct fjob { void (*f)(void); };
#define THREAD_NAME fw
#define THREAD_JOB struct fjob
#include "thread.h"
static int fwork(struct fjob *_Owned j) { void (*f)(void) = j->f; free(j); for (int i = 0; i < N; i++) if (i & 1) f(); return 0; }
static int work(struct job *_Owned j) { free(j); return 0; }
int main(void) {
  struct fjob *_Owned _Nullable j1 = calloc(1, sizeof *j1);
  struct fjob *_Owned _Nullable j2 = calloc(1, sizeof *j2);
  if (!j1 || !j2) { free(j1); free(j2); return 1; }
  j1->f = bump; j2->f = bump;
  struct fw a = {}, b = {}; fw_spawn(&a, fwork, j1); fw_spawn(&b, fwork, j2);
  fw_join(&a); fw_join(&b);
  return 0;
}
