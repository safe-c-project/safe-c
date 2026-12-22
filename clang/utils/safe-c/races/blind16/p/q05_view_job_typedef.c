#include <stdlib.h>
#include "text.h"
typedef struct str sv;
#define THREAD_NAME workers
#define THREAD_JOB sv
#include "thread.h"
static int work(sv *_Owned j) { long t = 0; for (int n = 0; n < 100000; n++) if (j->len) t += j->p[0]; free(j); return (int)(t & 1); }
int main(void) {
  char buf[8] = "abcdefg";
  sv *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  *j = (struct str){ buf, 7 };
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int n = 0; n < 100000; n++) buf[0] = (char)n;
  return workers_join(&w);
}
