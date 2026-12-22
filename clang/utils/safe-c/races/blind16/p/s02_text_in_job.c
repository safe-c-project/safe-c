#include <stdlib.h>
#include "text.h"
struct job { struct text t; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) { int r = (int)j->t.len; text_free(&j->t); free(j); return r; }
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  if (!text_add(&j->t, "abc", 3)) { text_free(&j->t); free(j); return 1; }
  struct workers w = {}; workers_spawn(&w, work, j);
  return workers_join(&w) != 3;
}
