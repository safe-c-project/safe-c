#include <stdlib.h>
#include "text.h"
struct job { char *_Owned _Nullable __counted_by(n) p; size_t n; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) {
  for (int k = 0; k < 100000; k++) if (j->p && j->n) j->p[0] = (char)(k & 63);
  free(_Take(j->p)); free(j); return 0;
}
int main(void) {
  struct job *_Owned _Nullable j = calloc(1, sizeof *j); if (!j) return 1;
  char *_Owned _Nullable b = calloc(8, 1);
  if (!b) { free(j); return 1; }
  struct str s = { b, 8 };
  j->p = b; j->n = 8;
  struct workers w = {}; workers_spawn(&w, work, j);
  long sum = 0;
  for (int k = 0; k < 100000; k++) if (s.len) sum += s.p[0];
  return workers_join(&w) + (int)(sum & 1);
}
