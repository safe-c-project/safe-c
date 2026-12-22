// both threads write into the struct passwd getpwuid returns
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
#include <pwd.h>
#include <unistd.h>
static int work(struct job *_Owned j) { int n = j->n; free(j);
  for (int i = 0; i < n / 100; i++) { struct passwd *_Nullable p = getpwuid(0); if (p) p->pw_uid = (uid_t)i; }
  return 0; }
int main(void) {
  struct workers a = {}, b = {};
  start(&a, work);
  start(&b, work);
  workers_join(&a);
  workers_join(&b);
  return 0;
}
