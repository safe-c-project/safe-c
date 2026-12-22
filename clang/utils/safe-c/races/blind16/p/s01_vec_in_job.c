#include <stdlib.h>
#define VEC_NAME ints
#define VEC_TYPE int
#include "vec.h"
struct job { struct ints v; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) { int s = 0; int x = 0; if (ints_get(&j->v, 0, &x)) s = x; ints_free(&j->v); free(j); return s; }
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  if (!ints_add(&j->v, 7)) { ints_free(&j->v); free(j); return 1; }
  struct workers w = {}; workers_spawn(&w, work, j);
  return workers_join(&w) != 7;
}
