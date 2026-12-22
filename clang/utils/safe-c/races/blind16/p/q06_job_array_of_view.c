#include <stdlib.h>
#include "text.h"
struct job { struct str s[1]; };
#define THREAD_NAME workers
#define THREAD_JOB struct job
#include "thread.h"
static int work(struct job *_Owned j) { long t = 0; for (int n = 0; n < 100000; n++) if (j->s[0].len) t += j->s[0].p[0]; free(j); return (int)(t & 1); }
int main(void) {
  char buf[8] = "abcdefg";
  struct job *_Owned _Nullable j = calloc(1, sizeof *j);
  if (!j) return 1;
  j->s[0] = (struct str){ buf, 7 };
  struct workers w = {}; workers_spawn(&w, work, j);
  for (int n = 0; n < 100000; n++) buf[0] = (char)n;
  return workers_join(&w);
}
